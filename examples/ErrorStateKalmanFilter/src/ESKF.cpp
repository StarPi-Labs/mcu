#include "ESKF.hpp"
#include <ArduinoEigenDense.h>

using namespace Eigen;
namespace {
    Matrix3f skew_symmetric3(const Vector3f& v) {
        Matrix3f m = Matrix3f::Zero();
        m(0, 1) = -v[2];
        m(0, 2) = v[1];
        m(1, 0) = v[2];
        m(1, 2) = -v[0];
        m(2, 0) = -v[1];
        m(2, 1) = v[0];

        return m;
    }

    Vector4f from_vec_to_quat(const Vector3f& v) {
        float phi2 = v.squaredNorm();
        Vector4f q;

        if (phi2 < 1e-4f) {
            q(0) = 1.0f - phi2 * 0.125f;
            q.tail<3>() = v * (0.5f - phi2 / 48.0f);
        } else {
            float phi = std::sqrt(phi2);
            float half_phi = 0.5f * phi;
            q(0) = std::cos(half_phi);
            q.tail<3>() = v * (std::sin(half_phi) / phi);
        }

        return q;
    }

    Matrix3f from_quat_to_rotation_matrix(const Vector4f& q) {
        Matrix3f R;
        R << q(0)*q(0) + q(1)*q(1) - q(2)*q(2) - q(3)*q(3), 2.0f*(q(1)*q(2) - q(0)*q(3)),                       2.0f*(q(1)*q(3) + q(0)*q(2)),
             2.0f*(q(1)*q(2) + q(0)*q(3)),                  q(0)*q(0) - q(1)*q(1) + q(2)*q(2) - q(3)*q(3),      2.0f*(q(2)*q(3) - q(0)*q(1)),
             2.0f*(q(1)*q(3) - q(0)*q(2)),                  2.0f*(q(2)*q(3) + q(0)*q(1)),                       q(0)*q(0) - q(1)*q(1) - q(2)*q(2) + q(3)*q(3);

    return R;
    }

    Matrix3f from_vec_to_rotation_matrix(const Vector3f& v) {
        float phi2 = v.squaredNorm();
        Matrix3f I = Matrix3f::Identity();

        if (phi2 < 1e-4f) { 
            const Matrix3f V_x = skew_symmetric3(v);
            return I + (1.0f - phi2 / 6.0f) * V_x + (0.5f - phi2 / 24.0f) * (V_x * V_x);
        }

        float phi = std::sqrt(phi2);
        Vector3f u = v / phi;
        Matrix3f u_x = skew_symmetric3(u);

        return I + std::sin(phi) * u_x + (1.0f - std::cos(phi)) * (u_x * u_x);
    }

    Vector4f quaternion_product(const Vector4f& p, const Vector4f& q) {
        Vector4f res;
        res <<  p(0)*q(0) - p(1)*q(1) - p(2)*q(2) - p(3)*q(3),
                p(0)*q(1) + p(1)*q(0) + p(2)*q(3) - p(3)*q(2),
                p(0)*q(2) - p(1)*q(3) + p(2)*q(0) + p(3)*q(1),
                p(0)*q(3) + p(1)*q(2) - p(2)*q(1) + p(3)*q(0);

        return res;
    }
}


void ESKF::predict(Vector3f a_m, Vector3f w_m) {
    // calcolo matrice di rotazione
    Matrix3f R = from_quat_to_rotation_matrix(q);

    // costruzione della Jacobiana di transizione
    Matrix<float, 15, 15> F_x = Matrix<float, 15, 15>::Identity();
    F_x.block<3, 3>(0, 3) = Matrix3f::Identity() * dt;
    F_x.block<3, 3>(3, 6) = -R * skew_symmetric3(a_m - a_b) * dt;
    F_x.block<3, 3>(3, 9) = -R * dt;
    F_x.block<3, 3>(6, 6) = from_vec_to_rotation_matrix((w_m - w_b) * dt).transpose();
    F_x.block<3, 3>(6, 12) = -Matrix3f::Identity() * dt;

    // update dello stato nominale x
    p += v * dt + 0.5f * (R * (a_m - a_b) + g) * dt * dt;
    v += (R * (a_m - a_b) + g) * dt;
    Vector4f delta_quat = from_vec_to_quat((w_m - w_b) * dt);
    q = quaternion_product(q, delta_quat);
    float n = q.norm();
    if (n > 1e-6f) q /= n;

    // propagazione della covarianza 
    P = F_x * P * F_x.transpose();
    P.block<3, 3>(3, 3) += V_i * Matrix3f::Identity();
    P.block<3, 3>(6, 6) += THETA_i * Matrix3f::Identity();
    P.block<3, 3>(9, 9) += A_i * Matrix3f::Identity();
    P.block<3, 3>(12, 12) += OMEGA_i * Matrix3f::Identity();

}

void ESKF::update_baro(float z_baro) {
    Matrix<float, 1, 15> H = Matrix<float, 1, 15>::Zero();
    H(0,2) = 1.0f;
    float V_baro = sigma_baro * sigma_baro;

    float S = H * P * H.transpose() + V_baro;
    Matrix<float, 15, 1> K = P * H.transpose() / S;

    // calcolo della media stimata dell'errore
    Matrix<float, 15, 1> err_x = K * (z_baro - p[2]);

    // update della covarianza P (forma di Joseph)
    P = (Matrix<float, 15, 15>::Identity() - K * H) * P * (Matrix<float, 15, 15>::Identity() - K * H).transpose() + 
        K * V_baro * K.transpose();

    injection_and_reset(err_x);
}

void ESKF::update_gps_pos(Vector3f p_gps) {
    Matrix<float, 3, 15> H = Matrix<float, 3, 15>::Zero();
    H.block<3, 3>(0, 0) = Matrix3f::Identity();
    Matrix3f V_gps_pos = Matrix3f::Zero();
    V_gps_pos(0, 0) = sigma_gps_xy * sigma_gps_xy;
    V_gps_pos(1, 1) = sigma_gps_xy * sigma_gps_xy;
    V_gps_pos(2, 2) = sigma_gps_z * sigma_gps_z;

    Matrix3f S = H * P * H.transpose() + V_gps_pos;
    Matrix<float, 15, 3> K = P * H.transpose() * S.inverse();

    // calcolo della media stimata dell'errore
    Matrix<float, 15, 1> err_x = K * (p_gps - p);

    // update della covarianza P (forma di Joseph)
    P = (Matrix<float, 15, 15>::Identity() - K * H) * P * (Matrix<float, 15, 15>::Identity() - K * H).transpose() + 
        K * V_gps_pos * K.transpose();

    injection_and_reset(err_x);
}

void ESKF::update_gps_vel(Vector3f v_gps) {
    Matrix<float, 3, 15> H = Matrix<float, 3, 15>::Zero();
    H.block<3, 3>(0, 3) = Matrix3f::Identity();
    Matrix3f V_gps_vel = Matrix3f::Zero();
    V_gps_vel(0, 0) = sigma_gps_v_xy * sigma_gps_v_xy;
    V_gps_vel(1, 1) = sigma_gps_v_xy * sigma_gps_v_xy;
    V_gps_vel(2, 2) = sigma_gps_v_z * sigma_gps_v_z;

    Matrix3f S = H * P * H.transpose() + V_gps_vel;
    Matrix<float, 15, 3> K = P * H.transpose() * S.inverse();

    // calcolo della media stimata dell'errore
    Matrix<float, 15, 1> err_x = K * (v_gps - v);

    // update della covarianza P (forma di Joseph)
    P = (Matrix<float, 15, 15>::Identity() - K * H) * P * (Matrix<float, 15, 15>::Identity() - K * H).transpose() + 
        K * V_gps_vel * K.transpose();

    injection_and_reset(err_x);
}

void ESKF::injection_and_reset(Matrix<float, 15, 1> err_x) {
    Vector3f err_p = err_x.segment<3>(0);
    Vector3f err_v = err_x.segment<3>(3);
    Vector3f err_theta = err_x.segment<3>(6);
    Vector3f err_a_b = err_x.segment<3>(9);
    Vector3f err_w_b = err_x.segment<3>(12);
    p += err_p;
    v += err_v;
    q = quaternion_product(q, from_vec_to_quat(err_theta));
    a_b += err_a_b;
    w_b += err_w_b;

    float n = q.norm();
    if (n > 1e-6f) q /= n;

    Matrix<float, 15, 15> G = Matrix<float, 15, 15>::Identity();
    G.block<3, 3>(6,6) = Matrix3f::Identity() - skew_symmetric3(0.5f  * err_theta);  //TODO: valutare se mettere semplicemente G = I_15 trascurando err_theta
    err_x.setZero();
    P = G * P * G.transpose();
}

void ESKF::init() {
    
    p.setZero();
    v.setZero();
    q << 1.0f, 0.0f, 0.0f, 0.0f;
    a_b.setZero();
    w_b.setZero();
    
    P.setZero();

    const float p0_xy  = 1.0f;    // [m]   (oppure sigma_gps_xy se parti da GPS grezzo)
    const float p0_z   = 1.0f;    // [m]   (oppure sigma_baro / sigma_gps_z)
    const float v0_xy  = 0.2f;    // [m/s] (fermo su rampa; 1.0f se incognita)
    const float v0_z   = 0.2f;    // [m/s]
    const float th0_rp = 0.08f;   // [rad] (~4.6 deg)
    const float th0_y  = 0.17f;   // [rad] (~10 deg; alza se non conosci lo yaw)
    const float ab0    = 0.25f;   // [m/s^2]
    const float wb0    = 0.01f;   // [rad/s] (~0.57 deg/s)

    P.diagonal() <<
        p0_xy*p0_xy,   p0_xy*p0_xy,   p0_z*p0_z,
        v0_xy*v0_xy,   v0_xy*v0_xy,   v0_z*v0_z,
        th0_rp*th0_rp, th0_rp*th0_rp, th0_y*th0_y,
        ab0*ab0,       ab0*ab0,       ab0*ab0,
        wb0*wb0,       wb0*wb0,       wb0*wb0;

    
}

const Vector3f ESKF::get_attitude_vector() {
    float qw = q(0);
    Vector3f qv = q.tail<3>();

    if (qw < 0.0f) {
        qw = -qw;
        qv = -qv;
    }

    float norm_v2 = qv.squaredNorm();
    float qw2 = qw * qw;
    if (qw2 + norm_v2 < 1e-12f) {
        return Vector3f::Zero();
    }

    if (norm_v2 < 1e-4f * qw2) {
        float scale = (2.0f / qw) * (1.0f - norm_v2 / (3.0f * qw2));
        return qv * scale;
    }

    float norm_v = std::sqrt(norm_v2);
    float phi = 2.0f * std::atan2(norm_v, qw);
    return qv * (phi / norm_v);
}

const Vector3f ESKF::get_angles() {
    float qw = q(0), qx = q(1), qy = q(2), qz = q(3);

    float roll = std::atan2(2.0f * (qw * qx + qy * qz), 1.0f - 2.0f * (qx * qx + qy * qy));

    float sinp = 2.0f * (qw * qy - qx * qz);
    if (sinp > 1.0f) sinp = 1.0f;
    else if (sinp < -1.0f) sinp = -1.0f; 
    float pitch = std::asin(sinp);

    float yaw = std::atan2(2.0f * (qw * qz + qx * qy), 1.0f - 2.0f * (qy * qy + qz * qz));

    return Vector3f(roll, pitch, yaw);
}
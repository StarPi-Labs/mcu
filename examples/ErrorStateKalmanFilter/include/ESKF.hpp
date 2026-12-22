#pragma once

#include <ArduinoEigenDense.h>

class ESKF {
private:
    const float dt = 0.01f;
    const Eigen::Vector3f g {0.0f, 0.0f, -9.81f};

    const float sigma_baro = 1.0f;
    const float sigma_gps_xy = 3.0f;
    const float sigma_gps_z = 6.0f;
    const float sigma_gps_v_xy = 0.3f;
    const float sigma_gps_v_z = 0.6f;

    const float sigma_acc_n = 0.1f;
    const float sigma_gyro_n = 0.005f;
    const float sigma_acc_b = 0.002f;
    const float sigma_gyro_b = 2.0e-4f;

    const Eigen::Matrix3f V_i = Eigen::Matrix3f::Identity() * (sigma_acc_n  * sigma_acc_n  * dt);
    const Eigen::Matrix3f THETA_i = Eigen::Matrix3f::Identity() * (sigma_gyro_n * sigma_gyro_n * dt);
    const Eigen::Matrix3f A_i = Eigen::Matrix3f::Identity() * (sigma_acc_b  * sigma_acc_b  * dt);
    const Eigen::Matrix3f OMEGA_i = Eigen::Matrix3f::Identity() * (sigma_gyro_b * sigma_gyro_b * dt);

    Eigen::Matrix<float, 15, 15> P;

    Eigen::Vector3f p;     // position
    Eigen::Vector3f v;     // velocity
    Eigen::Vector4f q;     // quaternion
    Eigen::Vector3f a_b;   // accelerometer bias
    Eigen::Vector3f w_b;   // gyrometer bias


    void injection_and_reset(Eigen::Matrix<float, 15, 1> err_x);

public:
    ESKF() { init(); }
    void init();
    void predict(const Eigen::Vector3f a_m, const Eigen::Vector3f w_m);
    void update_baro(float z_baro);
    void update_gps_pos(const Eigen::Vector3f p_gps);
    void update_gps_vel(const Eigen::Vector3f v_gps);

    const Eigen::Vector3f& get_position() const { return p; }
    const Eigen::Vector3f& get_velocity() const { return v; }
    const Eigen::Vector4f& get_quaternion() const { return q; }
    const Eigen::Vector3f& get_accel_bias() const { return a_b; }
    const Eigen::Vector3f& get_gyro_bias() const { return w_b; }

    const Eigen::Matrix<float, 15, 1> get_variances() const { return P.diagonal(); }
    const Eigen::Matrix<float, 15, 15>& get_covariance() const { return P; }

    const Eigen::Matrix<float, 16, 1> get_state() const {
        Eigen::Matrix<float, 16, 1> state;
        state << p, v, q, a_b, w_b;
        return state;
    }

    const Eigen::Vector3f get_attitude_vector();
    const Eigen::Vector3f get_angles();
};
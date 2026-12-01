#include <array>
#include "../lib/SparkFun_LIS331_ESP32.h"\

class Accelerometer {
    public:
        Accelerometer();
        void init(int addr);
        void sample_offset();
        float get_z_accel();
        float get_xy_accel();
        std::array<float, 3> get_accels();
    private:
        LIS331ESP lis;
        int sample_count;
        float summed_x_samples;
        float summed_y_samples;
        float summed_z_samples;
        float x_offset;
        float y_offset;
        float z_offset;
};
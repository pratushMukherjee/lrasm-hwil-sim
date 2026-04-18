#include "lrasm/sensors/gps.hpp"

namespace lrasm {

Gps::Gps(const SensorConfig& cfg, std::uint64_t subsystem_seed)
    : cfg_(cfg), rng_(subsystem_seed) {}

GpsMeasurement Gps::step(const TruthScene& scene) {
    GpsMeasurement m;
    if (scene.gps_denied) {
        m.valid = false;
        return m;
    }
    m.valid = true;
    m.position.x = scene.missile.position.x + rng_.normal(cfg_.gps_sigma_h_m);
    m.position.y = scene.missile.position.y + rng_.normal(cfg_.gps_sigma_h_m);
    m.position.z = scene.missile.position.z + rng_.normal(cfg_.gps_sigma_v_m);
    return m;
}

} // namespace lrasm

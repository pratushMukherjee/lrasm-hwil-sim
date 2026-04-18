#pragma once

namespace lrasm {

class ICountermeasure {
  public:
    virtual ~ICountermeasure() = default;

    // True if the countermeasure is currently producing signature at time t_s.
    virtual bool is_active(double t_s) const = 0;
};

} // namespace lrasm

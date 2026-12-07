#include "PracticalVsCircuit.hpp"

#include <cmath>
#include <vector>

/*
The temporary vector lives until the VoltageDivider constructor finishes,
so its data() pointer is valid for the whole base construction.
A negative RS or RL throws std::invalid_argument from Resistor::set_value.
*/
PracticalVsCircuit::PracticalVsCircuit(double vs, double rs, double rl)
    : VoltageDivider(vs, std::vector<double>{rs, rl}.data(), 2)
{
}

// Terminal voltage = ideal VS minus the drop across RS (equals the load voltage).
// The qualified call VoltageDivider:: is bound at compile time to the base version.
double PracticalVsCircuit::get_source_voltage() const
{
  return VoltageDivider::get_source_voltage() - get_resistor_voltage(0);
}

// Load is resistor 1; set_resistance also updates the node voltages.
void PracticalVsCircuit::set_load(double rl)
{
  set_resistance(1, rl);
}

// P_L = V_L^2 / R_L
double PracticalVsCircuit::get_load_power() const
{
  double vl = get_resistor_voltage(1);
  return vl * vl / get_resistance(1);
}

// Sets the load, then checks P_L against P_max = VS^2 / (4 RS) within 1e-9 W.
bool PracticalVsCircuit::maximum_power_transfer(double rl)
{
  set_load(rl);
  double vs = VoltageDivider::get_source_voltage(); // ideal source voltage
  double rs = get_resistance(0);
  double p_max = vs * vs / (4 * rs);
  return std::abs(get_load_power() - p_max) <= 1e-9;
}
#include "VoltageDivider.hpp"

#include <stdexcept>

//Layout with n resistors (n + 1 nodes, n + 1 components):
//Component 0     = VoltageSource, A -> node 0 (ground), B -> node 1
//Component i + 1 = Resistor i,    B -> node i + 1, A -> node i + 2
//The last resistor's A terminal returns to node 0.

#include "VoltageDivider.hpp"

#include <stdexcept>

/*
Layout with n resistors (n + 1 nodes, n + 1 components):
  Component 0     = VoltageSource, A -> node 0 (ground), B -> node 1
  Component i + 1 = Resistor i,    B -> node i + 1, A -> node i + 2
  The last resistor's A terminal returns to node 0.
*/
VoltageDivider::VoltageDivider(double v, double res[], int num_res)
    : Network(num_res + 1, num_res + 1)
{
  if (num_res < 1)
  {
    throw std::invalid_argument("Voltage divider needs at least one resistor");
  }

  // Create the source. Network takes ownership and deletes it later.
  VoltageSource *vs = new VoltageSource();
  set_component(0, vs);
  connect_component_terminal_a(0, 0);
  connect_component_terminal_b(0, 1);

  // Create the resistors in series.
  for (int i = 0; i < num_res; i++)
  {
    Resistor *r = new Resistor();
    set_component(i + 1, r);
    connect_component_terminal_b(i + 1, i + 1);
    if (i == num_res - 1)
    {
      connect_component_terminal_a(i + 1, 0); // last resistor returns to ground
    }
    else
    {
      connect_component_terminal_a(i + 1, i + 2);
    }
  }

  // Set values. A negative resistance throws from Resistor::set_value.
  set_component_value(0, v);
  for (int i = 0; i < num_res; i++)
  {
    set_component_value(i + 1, res[i]);
  }

  update_node_voltages();
}

int VoltageDivider::get_num_resistors() const
{
  return get_num_components() - 1;
}

double VoltageDivider::get_source_voltage() const
{
  return get_component_value(0);
}

double VoltageDivider::get_resistance(int idx) const
{
  check_resistor_idx(idx);
  return get_component_value(idx + 1);
}

double VoltageDivider::get_resistor_voltage(int idx) const
{
  check_resistor_idx(idx);
  return get_component_voltage(idx + 1);
}

// Series circuit: the same current flows through every component,
// so resistor 0's current is the loop current.
double VoltageDivider::get_loop_current() const
{
  return get_component_current(1);
}

void VoltageDivider::set_source_voltage(double v)
{
  set_component_value(0, v);
  update_node_voltages();
}

void VoltageDivider::set_resistance(int idx, double r)
{
  check_resistor_idx(idx);
  set_component_value(idx + 1, r);
  update_node_voltages();
}

//Loop current I = Vs / (sum of resistances).
//Node 1 = Vs; each following node drops by I * R across the resistor before it.
//Node 0 (ground) stays at 0.

void VoltageDivider::update_node_voltages()
{
  int n = get_num_resistors();
  // Read the ideal source value directly. get_source_voltage() is virtual, so
  // in a PracticalVsCircuit it would return the terminal voltage instead.
  double vs = get_component_value(0);

  double total = 0;
  for (int i = 0; i < n; i++)
  {
    total += get_resistance(i);
  }

  // Assumption: if every resistance is 0, the current is undefined;
  // treat it as 0 so no division by zero occurs.
  double current = (total == 0) ? 0 : vs / total;

  set_node_voltage(0, 0);
  set_node_voltage(1, vs);
  for (int i = 0; i < n - 1; i++)
  {
    // Node i + 2 is below resistor i, whose top is node i + 1.
    set_node_voltage(i + 2, get_node_voltage(i + 1) - current * get_resistance(i));
  }
}

void VoltageDivider::check_resistor_idx(int idx) const
{
  if (idx < 0 || idx >= get_num_resistors())
  {
    throw std::out_of_range("Resistor index out of range");
  }
}
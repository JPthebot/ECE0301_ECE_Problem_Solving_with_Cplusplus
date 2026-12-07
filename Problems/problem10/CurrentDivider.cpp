#include "CurrentDivider.hpp"

#include <stdexcept>

/*
Layout with n resistors (2 nodes, n + 1 components), all in parallel:
  Component 0     = CurrentSource, A -> node 0 (ground), B -> node 1
  Component i + 1 = Resistor i,    A -> node 0,          B -> node 1
With B as "+", a positive node 1 voltage gives a positive voltage and
current for every resistor.
*/
CurrentDivider::CurrentDivider(double c, double res[], int num_res)
    : Network(2, num_res + 1)
{
  if (num_res < 1)
  {
    throw std::invalid_argument("Current divider needs at least one resistor");
  }

  // Create the source. Network takes ownership and deletes it later.
  CurrentSource *cs = new CurrentSource();
  set_component(0, cs);
  connect_component_terminal_a(0, 0);
  connect_component_terminal_b(0, 1);

  // Create the resistors in parallel, all between node 0 and node 1.
  for (int i = 0; i < num_res; i++)
  {
    Resistor *r = new Resistor();
    set_component(i + 1, r);
    connect_component_terminal_a(i + 1, 0);
    connect_component_terminal_b(i + 1, 1);
  }

  // Set values. A negative resistance throws from Resistor::set_value.
  set_component_value(0, c);
  for (int i = 0; i < num_res; i++)
  {
    set_component_value(i + 1, res[i]);
  }

  update_node_voltage();
}

int CurrentDivider::get_num_resistors() const
{
  return get_num_components() - 1;
}

double CurrentDivider::get_source_current() const
{
  return get_component_current(0);
}

double CurrentDivider::get_resistance(int idx) const
{
  check_resistor_idx(idx);
  return get_component_value(idx + 1);
}

// All resistors are in parallel, so resistor 0's voltage is every resistor's voltage.
double CurrentDivider::get_resistor_voltage() const
{
  return get_component_voltage(1);
}

// Uses Ohm's law through Resistor::get_current, not the current divider equation.
double CurrentDivider::get_resistor_current(int idx) const
{
  check_resistor_idx(idx);
  return get_component_current(idx + 1);
}

void CurrentDivider::set_source_current(double c)
{
  set_component_value(0, c);
  update_node_voltage();
}

void CurrentDivider::set_resistance(int idx, double r)
{
  check_resistor_idx(idx);
  set_component_value(idx + 1, r);
  update_node_voltage();
}

/*
V = I * R_eq, where 1 / R_eq = sum of 1 / R_i.
Equivalently V = I / (sum of conductances 1 / R_i).
A 0-ohm resistor is a short circuit, so node 1 is pulled to 0 V.
*/
void CurrentDivider::update_node_voltage()
{
  int n = get_num_resistors();
  double conductance = 0;
  for (int i = 0; i < n; i++)
  {
    double r = get_resistance(i);
    if (r == 0)
    {
      set_node_voltage(1, 0); // short circuit
      return;
    }
    conductance += 1.0 / r;
  }
  set_node_voltage(1, get_source_current() / conductance);
}

void CurrentDivider::check_resistor_idx(int idx) const
{
  if (idx < 0 || idx >= get_num_resistors())
  {
    throw std::out_of_range("Resistor index out of range");
  }
}
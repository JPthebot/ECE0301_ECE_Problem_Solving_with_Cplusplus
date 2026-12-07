#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include <stdexcept>
#include <cmath>

#include "Node.hpp"
#include "Component.hpp"
#include "VoltageSource.hpp"
#include "CurrentSource.hpp"
#include "Resistor.hpp"

#include "Network.hpp"
#include "VoltageDivider.hpp"
#include "CurrentDivider.hpp"
#include "PracticalVsCircuit.hpp"

const double THRESHOLD = 1e-9;

bool compare_double(double val1, double val2)
{
  double diff = std::abs(val1 - val2);
  return (diff <= THRESHOLD);
}

// VoltageSource class unit tests
TEST_CASE("Network: Test VoltageSource", "[network]")
{
  VoltageSource vs;

  // test inherited behavior
  REQUIRE(vs.get_node_a() == nullptr);
  REQUIRE(vs.get_node_b() == nullptr);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(vs.set_node_a(node1ptr));
  REQUIRE_NOTHROW(vs.set_node_b(node2ptr));
  REQUIRE(vs.get_node_a() == node1ptr);
  REQUIRE(vs.get_node_b() == node2ptr);
  REQUIRE(compare_double(vs.get_voltage(), 0));

  // test source voltage, should start as 0 from Component default
  double voltage = 3.3;
  REQUIRE(compare_double(vs.get_voltage(), 0));
  vs.set_value(voltage);
  // source voltage should be independent of node voltages
  REQUIRE(compare_double(vs.get_voltage(), voltage));

  // construct with pointers, test that source voltage is separate from terminal voltages
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  VoltageSource vs2(node1ptr, node2ptr);
  REQUIRE(compare_double(vs2.get_voltage(), 0));
  vs2.set_value(-voltage);
  REQUIRE(compare_double(vs2.get_voltage(), -voltage));

  delete node1ptr;
  delete node2ptr;
}

// CurrentSource class unit tests
TEST_CASE("Network: Test CurrentSource", "[network]")
{
  // test inherited behavior
  CurrentSource cs;

  REQUIRE(cs.get_node_a() == nullptr);
  REQUIRE(cs.get_node_b() == nullptr);
  REQUIRE_THROWS_AS(cs.get_voltage(), std::logic_error);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(cs.set_node_a(node1ptr));
  REQUIRE_NOTHROW(cs.set_node_b(node2ptr));
  REQUIRE(cs.get_node_a() == node1ptr);
  REQUIRE(cs.get_node_b() == node2ptr);
  REQUIRE(compare_double(cs.get_voltage(), 0));

  // test source current, should start as 0 from Component default
  double current = 3.3;
  REQUIRE(compare_double(cs.get_current(), 0));
  cs.set_value(current);
  REQUIRE(compare_double(cs.get_current(), current));

  // construct with pointers, test current and voltage
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  CurrentSource cs2(node1ptr, node2ptr);
  REQUIRE(compare_double(cs2.get_current(), 0));
  cs2.set_value(-current);
  REQUIRE(compare_double(cs2.get_voltage(), v2 - v1));
  REQUIRE(compare_double(cs2.get_current(), -current));

  delete node1ptr;
  delete node2ptr;
}

// Resistor class unit tests
TEST_CASE("Network: Test Resistor", "[network]")
{
  // test inheritance
  Resistor r;

  REQUIRE(r.get_node_a() == nullptr);
  REQUIRE(r.get_node_b() == nullptr);
  REQUIRE_THROWS_AS(r.get_voltage(), std::logic_error);

  Node *node1ptr = new Node();
  Node *node2ptr = new Node();
  REQUIRE_NOTHROW(r.set_node_a(node1ptr));
  REQUIRE_NOTHROW(r.set_node_b(node2ptr));
  REQUIRE(r.get_node_a() == node1ptr);
  REQUIRE(r.get_node_b() == node2ptr);
  REQUIRE(compare_double(r.get_voltage(), 0));

  // test resistance, should start as 0 from Component default
  double resistance = 590;
  REQUIRE(compare_double(r.get_value(), 0));
  r.set_value(0); // 0 resistance is allowed
  r.set_value(resistance);
  REQUIRE(compare_double(r.get_value(), resistance));

  // test negative resistance
  REQUIRE_THROWS_AS(r.set_value(-resistance), std::invalid_argument);

  // test current
  double v1 = 5.2, v2 = 1.3;
  node1ptr->set_voltage(v1);
  node2ptr->set_voltage(v2);
  REQUIRE(compare_double(r.get_current(), (v2 - v1) / resistance));

  // test get_current throws
  r.set_node_a(nullptr);
  // node a nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_b(nullptr);
  // both nodes nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_a(node1ptr);
  // node b still nullptr
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  r.set_node_b(node2ptr);
  // valid
  REQUIRE(compare_double(r.get_current(), (v2 - v1) / resistance));
  // div by 0
  r.set_value(0);
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);

  delete node1ptr;
  delete node2ptr;
}

// General unit tests of overriding and dynamic binding
TEST_CASE("Network: Test overriding and dynamic binding", "[network]")
{
  Component c;
  Resistor r;
  Component *c_ptr = new Resistor();

  REQUIRE_NOTHROW(c.set_value(-1));
  REQUIRE_THROWS_AS(r.set_value(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(c_ptr->set_value(-1), std::invalid_argument);

  c.set_value(0);
  r.set_value(0);
  c_ptr->set_value(0);
  REQUIRE_NOTHROW(c.get_current());
  REQUIRE_THROWS_AS(r.get_current(), std::logic_error);
  REQUIRE_THROWS_AS(c_ptr->get_current(), std::logic_error);

  double val = 0.1;
  Component c_base(val);
  VoltageSource vs(val);
  CurrentSource cs(val);
  Component *c_ptr1 = new VoltageSource(val);
  Component *c_ptr2 = new CurrentSource(val);

  REQUIRE(compare_double(c_base.get_current(), 0.0));
  REQUIRE(compare_double(vs.get_current(), 0.0));
  REQUIRE(compare_double(cs.get_current(), val));
  REQUIRE(compare_double(c_ptr1->get_current(), 0.0));
  REQUIRE(compare_double(c_ptr2->get_current(), val));

  REQUIRE_THROWS_AS(c_base.get_voltage(), std::logic_error);
  REQUIRE(compare_double(vs.get_voltage(), val));
  REQUIRE_THROWS_AS(cs.get_voltage(), std::logic_error);
  REQUIRE(compare_double(c_ptr1->get_voltage(), val));
  REQUIRE_THROWS_AS(c_ptr2->get_voltage(), std::logic_error);

  delete c_ptr;
  delete c_ptr1;
  delete c_ptr2;
}

// Write your own test cases here.

// Uncomment these partial test cases when you are ready to test the dividers.

// Replace the commented-out VoltageDivider test in test_network.cpp with this.
// Expected values worked by hand: 5 V, 200 + 400 = 600 ohms, I = 5/600 A.
TEST_CASE("Network: Test VoltageDivider", "[network]")
{
  double voltage = 5.0;
  const int num = 2;
  double res[num] = {200, 400};
  VoltageDivider div(voltage, res, num);

  // structure
  REQUIRE(div.get_num_resistors() == 2);
  REQUIRE(div.get_num_nodes() == 3);
  REQUIRE(div.get_num_components() == 3);

  // values after construction
  REQUIRE(compare_double(div.get_source_voltage(), 5.0));
  REQUIRE(compare_double(div.get_resistance(0), 200));
  REQUIRE(compare_double(div.get_resistance(1), 400));
  REQUIRE(compare_double(div.get_loop_current(), 5.0 / 600));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 5.0 * 200 / 600));
  REQUIRE(compare_double(div.get_resistor_voltage(1), 5.0 * 400 / 600));
  REQUIRE(compare_double(div.get_node_voltage(0), 0));
  REQUIRE(compare_double(div.get_node_voltage(1), 5.0));
  REQUIRE(compare_double(div.get_node_voltage(2), 5.0 * 400 / 600));

  // change the source voltage: 10 V over 600 ohms
  div.set_source_voltage(10.0);
  REQUIRE(compare_double(div.get_source_voltage(), 10.0));
  REQUIRE(compare_double(div.get_loop_current(), 10.0 / 600));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 10.0 * 200 / 600));
  REQUIRE(compare_double(div.get_resistor_voltage(1), 10.0 * 400 / 600));
  REQUIRE(compare_double(div.get_node_voltage(2), 10.0 * 400 / 600));

  // change a resistance: 10 V over 200 + 200 ohms, equal split
  div.set_resistance(1, 200);
  REQUIRE(compare_double(div.get_resistance(1), 200));
  REQUIRE(compare_double(div.get_loop_current(), 10.0 / 400));
  REQUIRE(compare_double(div.get_resistor_voltage(0), 5.0));
  REQUIRE(compare_double(div.get_resistor_voltage(1), 5.0));
  REQUIRE(compare_double(div.get_node_voltage(2), 5.0));

  // index exceptions
  REQUIRE_THROWS_AS(div.get_resistance(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistance(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_voltage(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(2, 100), std::out_of_range);

  // negative resistance
  REQUIRE_THROWS_AS(div.set_resistance(0, -1), std::invalid_argument);
  REQUIRE(compare_double(div.get_resistance(0), 200)); // unchanged

  // constructor exceptions
  REQUIRE_THROWS_AS(VoltageDivider(5.0, res, 0), std::invalid_argument);
  double bad[num] = {200, -400};
  REQUIRE_THROWS_AS(VoltageDivider(5.0, bad, num), std::invalid_argument);

  // three resistors: check every node, including the last one back to ground
  double res3[3] = {100, 200, 300};
  VoltageDivider div3(6.0, res3, 3);
  REQUIRE(div3.get_num_nodes() == 4);
  REQUIRE(compare_double(div3.get_loop_current(), 0.01));
  REQUIRE(compare_double(div3.get_node_voltage(1), 6.0));
  REQUIRE(compare_double(div3.get_node_voltage(2), 5.0));
  REQUIRE(compare_double(div3.get_node_voltage(3), 3.0));
  REQUIRE(compare_double(div3.get_resistor_voltage(2), 3.0));
}

// Replace the commented-out CurrentDivider test in test_network.cpp with this.
// Expected values worked by hand: 6 mA into 15k || 75k = 12.5k, so V = 75 V.
TEST_CASE("Network: Test CurrentDivider", "[network]")
{
  double current = 0.006;
  const int num = 2;
  double res[num] = {15000, 75000};
  CurrentDivider div(current, res, num);

  // structure
  REQUIRE(div.get_num_resistors() == 2);
  REQUIRE(div.get_num_nodes() == 2);
  REQUIRE(div.get_num_components() == 3);

  // values after construction
  REQUIRE(compare_double(div.get_source_current(), 0.006));
  REQUIRE(compare_double(div.get_resistance(0), 15000));
  REQUIRE(compare_double(div.get_resistance(1), 75000));
  REQUIRE(compare_double(div.get_node_voltage(0), 0));
  REQUIRE(compare_double(div.get_node_voltage(1), 75.0));
  REQUIRE(compare_double(div.get_resistor_voltage(), 75.0));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.005));
  REQUIRE(compare_double(div.get_resistor_current(1), 0.001));
  // KCL: resistor currents sum to the source current
  REQUIRE(compare_double(div.get_resistor_current(0) + div.get_resistor_current(1),
                         div.get_source_current()));

  // change the source current: 12 mA, V doubles to 150 V
  div.set_source_current(0.012);
  REQUIRE(compare_double(div.get_source_current(), 0.012));
  REQUIRE(compare_double(div.get_resistor_voltage(), 150.0));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.010));
  REQUIRE(compare_double(div.get_resistor_current(1), 0.002));

  // change a resistance: 15k || 15k = 7.5k, V = 90 V, equal split
  div.set_resistance(1, 15000);
  REQUIRE(compare_double(div.get_resistance(1), 15000));
  REQUIRE(compare_double(div.get_resistor_voltage(), 90.0));
  REQUIRE(compare_double(div.get_resistor_current(0), 0.006));
  REQUIRE(compare_double(div.get_resistor_current(1), 0.006));

  // short circuit: a 0-ohm resistor pulls the voltage to 0
  div.set_resistance(0, 0);
  REQUIRE(compare_double(div.get_resistor_voltage(), 0));
  REQUIRE(compare_double(div.get_resistor_current(1), 0));
  REQUIRE_THROWS_AS(div.get_resistor_current(0), std::logic_error); // divide by 0
  div.set_resistance(0, 15000); // restore

  // index exceptions
  REQUIRE_THROWS_AS(div.get_resistance(-1), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistance(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.get_resistor_current(2), std::out_of_range);
  REQUIRE_THROWS_AS(div.set_resistance(2, 100), std::out_of_range);

  // negative resistance
  REQUIRE_THROWS_AS(div.set_resistance(0, -1), std::invalid_argument);
  REQUIRE(compare_double(div.get_resistance(0), 15000)); // unchanged

  // constructor exceptions
  REQUIRE_THROWS_AS(CurrentDivider(0.006, res, 0), std::invalid_argument);
  double bad[num] = {15000, -75000};
  REQUIRE_THROWS_AS(CurrentDivider(0.006, bad, num), std::invalid_argument);

  // three equal resistors: 3k || 3k || 3k = 1k, 3 mA gives 3 V, 1 mA each
  double res3[3] = {3000, 3000, 3000};
  CurrentDivider div3(0.003, res3, 3);
  REQUIRE(div3.get_num_nodes() == 2);
  REQUIRE(compare_double(div3.get_resistor_voltage(), 3.0));
  for (int i = 0; i < 3; i++)
  {
    REQUIRE(compare_double(div3.get_resistor_current(i), 0.001));
  }
}


// Hand-worked values: VS = 10 V, RS = 50, RL = 150 -> I = 0.05 A,
// V_RS = 2.5 V, V_L = 7.5 V, P_L = 7.5^2 / 150 = 0.375 W, P_max = 100 / 200 = 0.5 W.
TEST_CASE("Network: Test PracticalVsCircuit", "[network]")
{
  PracticalVsCircuit pvs(10.0, 50, 150);

  // behavior after construction
  REQUIRE(pvs.get_num_resistors() == 2);
  REQUIRE(compare_double(pvs.get_resistance(0), 50));
  REQUIRE(compare_double(pvs.get_resistance(1), 150));
  REQUIRE(compare_double(pvs.get_loop_current(), 0.05));
  REQUIRE(compare_double(pvs.get_source_voltage(), 7.5)); // terminal voltage
  REQUIRE(compare_double(pvs.get_resistor_voltage(1), 7.5));
  REQUIRE(compare_double(pvs.get_load_power(), 0.375));

  // after set_load: RL = 100 -> I = 1/15 A, V_L = 20/3 V, P_L = 4/9 W
  pvs.set_load(100);
  REQUIRE(compare_double(pvs.get_resistance(1), 100));
  REQUIRE(compare_double(pvs.get_source_voltage(), 20.0 / 3));
  REQUIRE(compare_double(pvs.get_node_voltage(2), 20.0 / 3)); // node voltages updated
  REQUIRE(compare_double(pvs.get_load_power(), 4.0 / 9));

  // maximum power transfer: matched load RL = RS
  REQUIRE(pvs.maximum_power_transfer(50));
  REQUIRE(compare_double(pvs.get_resistance(1), 50)); // circuit changed by the call
  REQUIRE(compare_double(pvs.get_load_power(), 0.5));
  REQUIRE(compare_double(pvs.get_source_voltage(), 5.0));

  // unmatched loads on both sides deliver less power
  REQUIRE_FALSE(pvs.maximum_power_transfer(25));
  REQUIRE(pvs.get_load_power() < 0.5);
  REQUIRE_FALSE(pvs.maximum_power_transfer(150));
  REQUIRE(compare_double(pvs.get_load_power(), 0.375));

  // exceptions
  REQUIRE_THROWS_AS(PracticalVsCircuit(10.0, -50, 150), std::invalid_argument);
  REQUIRE_THROWS_AS(PracticalVsCircuit(10.0, 50, -150), std::invalid_argument);
  REQUIRE_THROWS_AS(pvs.set_load(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(pvs.maximum_power_transfer(-1), std::invalid_argument);
  REQUIRE(compare_double(pvs.get_resistance(1), 150)); // unchanged after throws
}

TEST_CASE("Network: Test PracticalVsCircuit binding", "[network]")
{
  // dynamic vs. static binding through a VoltageDivider pointer
  VoltageDivider *vd_ptr = new PracticalVsCircuit(10.0, 50, 150);
  REQUIRE(compare_double(vd_ptr->get_source_voltage(), 7.5));                   // dynamic: override
  REQUIRE(compare_double(vd_ptr->VoltageDivider::get_source_voltage(), 10.0)); // static: base version

  // access through a Network pointer
  Network *net_ptr = new PracticalVsCircuit(10.0, 50, 150);
  REQUIRE(compare_double(net_ptr->get_node_voltage(0), 0));
  REQUIRE(compare_double(net_ptr->get_node_voltage(1), 10.0));
  REQUIRE(compare_double(net_ptr->get_node_voltage(2), 7.5));

  // safe only because ~Network is virtual
  delete vd_ptr;
  delete net_ptr;

  // one Resistor reached through a base reference and a base pointer
  Resistor r(100);
  Component &c_ref = r;
  Component *c_ptr = &r;
  REQUIRE_THROWS_AS(c_ref.set_value(-1), std::invalid_argument);
  REQUIRE_THROWS_AS(c_ptr->set_value(-1), std::invalid_argument);
  REQUIRE(compare_double(r.get_value(), 100)); // unchanged
}

//TEST C
TEST_CASE("Test C"){
  double res[4] = {1000,2000,3000,4000};
  VoltageDivider div(20.0,res,4);

  REQUIRE(std::abs(div.get_loop_current() - 0.002) < 1e-9);
  REQUIRE(std::abs(div.get_resistor_voltage(2) - 6.0) < 1e-9);
  REQUIRE(std::abs(div.get_resistor_voltage(3) - 8.0) < 1e-9);
  REQUIRE(std::abs(div.get_node_voltage(2) - 18.0) < 1e-9);
  REQUIRE(std::abs(div.get_node_voltage(3) - 14.0) < 1e-9);
  REQUIRE(std::abs(div.get_node_voltage(4) - 8.0) < 1e-9);

  div.set_resistance(0, 2000);
  div.set_resistance(1, 1000);

  REQUIRE(std::abs(div.get_loop_current() - 0.002) < 1e-9);
  REQUIRE(std::abs(div.get_resistor_voltage(2) - 6.0) < 1e-9);
  REQUIRE(std::abs(div.get_resistor_voltage(3) - 8.0) < 1e-9);
  REQUIRE(std::abs(div.get_node_voltage(3) - 14.0) < 1e-9);
  REQUIRE(std::abs(div.get_node_voltage(4) - 8.0) < 1e-9);

  
  REQUIRE(std::abs(div.get_node_voltage(2) - 16.0) < 1e-9);
}


class PracticalIsCircuit : public CurrentDivider
   {
    public:
    //constructor
    PracticalIsCircuit(double is, double rs, double rl) : CurrentDivider(is, std::vector<double>{rs, rl}.data(), 2) {}
    //ask for I= load
    double get_load_current() const { return get_resistor_current(1);}

    //chng res val
    void set_load(double r1){set_resistance(1,r1);}

   };

TEST_CASE("Checkoff 10 Task A: PracticalIsCircuit", "[checkoff]") {
  PracticalIsCircuit pis(0.1, 1000, 3000);
  REQUIRE(std::abs(pis.get_load_current() - 0.025) < 1e-9);   // 0.1 * 1k / (1k + 3k)
  pis.set_load(1000);
  REQUIRE(std::abs(pis.get_load_current() - 0.05) < 1e-9);    // matched load: half the source current
  REQUIRE(std::abs(pis.get_resistance(1) - 1000) < 1e-9);
  REQUIRE_THROWS_AS(pis.set_load(-1), std::invalid_argument);
}
#include "control.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    Control c;
    CHECK(!c.play()); CHECK(c.observe(1)); CHECK(c.play());
    auto stale = *c.propose(); c.invalidate(); CHECK(!c.dispatch(stale));
    stale = *c.propose(); CHECK(c.observe(2)); CHECK(!c.dispatch(stale));
    auto id = *c.dispatch(*c.propose()); CHECK(!c.propose());
    c.request(Owner::human); CHECK(!c.human_input()); CHECK(!c.propose());
    CHECK(!c.settle(id+1, Outcome::verified, 3));
    CHECK(!c.settle(id, Outcome::verified, 2));
    CHECK(c.settle(id, Outcome::verified, 3)); CHECK(c.human_input());
    CHECK(!c.play()); c.request(Owner::paused); CHECK(c.human_input());
    CHECK(!c.handback(2)); CHECK(c.handback(4)); CHECK(!c.propose()); CHECK(c.play());
    id = *c.dispatch(*c.propose()); CHECK(c.settle(id, Outcome::uncertain, 4));
    CHECK(c.uncertain()); CHECK(!c.play()); CHECK(!c.propose());
    c.request(Owner::human); CHECK(c.human_input()); CHECK(!c.handback(5));
    CHECK(!c.reconcile(3)); CHECK(c.reconcile(5)); CHECK(c.handback(5)); CHECK(c.play());
    stale = *c.propose(); c.request(Owner::paused); CHECK(!c.dispatch(stale));
    CHECK(c.play()); CHECK(!c.dispatch(stale));
    id = *c.dispatch(*c.propose()); c.request(Owner::human);
    CHECK(c.settle(id, Outcome::uncertain, 5)); CHECK(c.human_input()); CHECK(c.uncertain());
    CHECK(c.reconcile(6)); CHECK(c.handback(6)); CHECK(c.play());
    std::cout << "native ownership scenarios passed\n";
}

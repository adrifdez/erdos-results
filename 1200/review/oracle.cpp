#include "cadical.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>

static std::vector<int> primes_up_to(int n) {
  std::vector<int> result;
  for (int candidate = 2; candidate <= n; candidate++) {
    bool is_prime = true;
    for (int d = 2; d * d <= candidate; d++)
      if (candidate % d == 0) { is_prime = false; break; }
    if (is_prime) result.push_back(candidate);
  }
  return result;
}

int main(int argc, char **argv) {
  if (argc < 2) { std::fprintf(stderr, "usage: oracle N\n"); return 1; }
  const int n_max = std::atoi(argv[1]);
  const std::vector<int> primes = primes_up_to(n_max);
  CaDiCaL::Solver solver;
  solver.set("quiet", 1);
  int next_var = 1;
  std::map<int, int> selector_of;
  std::map<int, std::vector<int>> residue_vars;
  for (int p : primes) {
    selector_of[p] = next_var++;
    std::vector<int> vars(p);
    for (int r = 0; r < p; r++) vars[r] = next_var++;
    residue_vars[p] = vars;
  }
  for (int p : primes) {
    const std::vector<int> &vars = residue_vars[p];
    for (int r = 0; r < p; r++) {
      solver.add(-vars[r]);
      solver.add(selector_of[p]);
      solver.add(0);
      for (int t = r + 1; t < p; t++) {
        solver.add(-vars[r]);
        solver.add(-vars[t]);
        solver.add(0);
      }
    }
  }
  for (int n = 1; n <= n_max; n++) {
    for (int p : primes) solver.add(residue_vars[p][n % p]);
    solver.add(0);
  }
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream in(line);
    std::string command;
    in >> command;
    if (command == "Q") {
      std::vector<int> excluded;
      int p;
      while (in >> p) excluded.push_back(p);
      for (int e : excluded) solver.assume(-selector_of.at(e));
      const int status = solver.solve();
      if (status == 10) {
        std::cout << "SAT";
        for (int q : primes) {
          for (int r = 0; r < q; r++)
            if (solver.val(residue_vars[q][r]) > 0) std::cout << " " << q << ":" << r;
        }
        std::cout << std::endl;
      } else if (status == 20) {
        std::cout << "UNSAT";
        for (int e : excluded)
          if (solver.failed(-selector_of.at(e))) std::cout << " " << e;
        std::cout << std::endl;
      } else {
        std::cout << "UNKNOWN" << std::endl;
      }
    } else if (command == "L") {
      int conflicts;
      in >> conflicts;
      solver.limit("conflicts", conflicts);
      std::cout << "OK" << std::endl;
    } else if (command == "X") {
      break;
    }
  }
  return 0;
}

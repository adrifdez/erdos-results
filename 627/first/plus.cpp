#include <array>
#include <cstdint>
#include <iostream>
#include <string>

using Mask = std::uint32_t;

int main() {
  for (std::string line; std::getline(std::cin, line);) {
    const int order = line[0] - 63;
    std::array<Mask, 32> adjacency{};
    int bit = 0;
    for (int column = 1; column < order; ++column)
      for (int row = 0; row < column; ++row, ++bit)
        if (((line[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) {
          adjacency[row] |= Mask{1} << column;
          adjacency[column] |= Mask{1} << row;
        }
    bool good = true;
    for (int a = 0; a < order && good; ++a)
      for (int b = 0; b < a && good; ++b) good = ((adjacency[a] >> b) & 1) || (adjacency[a] & adjacency[b]);
    if (good) std::cout << line << "\n";
  }
}

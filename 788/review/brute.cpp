#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

int main(int argc, char** argv) {
  const int n = std::atoi(argv[1]);
  const int threads = argc > 2 ? std::atoi(argv[2]) : 4;
  const int blockerCount = 2 * n - 1;
  const uint64_t tableSize = uint64_t{1} << blockerCount;
  std::vector<uint8_t> best(tableSize, 0);
  const int candidateCount = n - 1;
  for (uint64_t chosen = 0; chosen < (uint64_t{1} << candidateCount); ++chosen) {
    uint64_t sums = 0;
    for (int i = 0; i < candidateCount; ++i)
      for (int j = i + 1; j < candidateCount; ++j)
        if ((chosen >> i & 1) && (chosen >> j & 1)) {
          const int sum = (n + 1 + i) + (n + 1 + j);
          sums |= uint64_t{1} << (sum - (2 * n + 1));
        }
    best[sums] = std::max<uint8_t>(best[sums], std::popcount(chosen));
  }
  const int blockBits = std::min(blockerCount, 20);
  const auto inParallel = [&](uint64_t total, auto body) {
    std::vector<std::thread> pool;
    for (int worker = 0; worker < threads; ++worker)
      pool.emplace_back([&, worker] {
        for (uint64_t item = worker; item < total; item += threads) body(item);
      });
    for (auto& thread : pool) thread.join();
  };
  inParallel(tableSize >> blockBits, [&](uint64_t block) {
    uint8_t* data = best.data() + (block << blockBits);
    for (int bit = 0; bit < blockBits; ++bit) {
      const uint64_t half = uint64_t{1} << bit;
      for (uint64_t base = 0; base < (uint64_t{1} << blockBits); base += 2 * half)
        for (uint64_t low = 0; low < half; ++low) data[base + half + low] = std::max(data[base + half + low], data[base + low]);
    }
  });
  for (int bit = blockBits; bit < blockerCount; ++bit) {
    const uint64_t strideBlocks = uint64_t{1} << (bit - blockBits);
    inParallel(tableSize >> blockBits, [&](uint64_t block) {
      if (!(block & strideBlocks)) return;
      uint8_t* upper = best.data() + (block << blockBits);
      const uint8_t* lower = best.data() + ((block ^ strideBlocks) << blockBits);
      for (uint64_t low = 0; low < (uint64_t{1} << blockBits); ++low) upper[low] = std::max(upper[low], lower[low]);
    });
  }
  std::vector<std::vector<int>> cheapest(threads, std::vector<int>(n + 1, 1000));
  std::vector<int> smallestTotal(threads, 1000);
  std::vector<std::thread> pool;
  for (int worker = 0; worker < threads; ++worker)
    pool.emplace_back([&, worker] {
      const uint64_t from = tableSize / threads * worker;
      const uint64_t to = worker + 1 == threads ? tableSize : tableSize / threads * (worker + 1);
      for (uint64_t blockers = from; blockers < to; ++blockers) {
        const int size = std::popcount(blockers);
        const int largest = best[(tableSize - 1) ^ blockers];
        smallestTotal[worker] = std::min(smallestTotal[worker], size + largest);
        cheapest[worker][largest] = std::min(cheapest[worker][largest], size);
      }
    });
  for (auto& thread : pool) thread.join();
  std::printf("n=%d f=%d K:", n, *std::min_element(smallestTotal.begin(), smallestTotal.end()));
  int running = 1000;
  for (int s = 1; s <= n - 1; ++s) {
    for (int worker = 0; worker < threads; ++worker) running = std::min(running, cheapest[worker][s]);
    std::printf(" %d", running);
  }
  std::printf("\n");
}

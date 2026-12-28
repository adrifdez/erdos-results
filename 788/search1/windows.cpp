#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <omp.h>

using SumSet = unsigned __int128;
using VertexSet = uint64_t;

constexpr int maxVertices = 62;

struct Problem {
  int vertices;
  int independence;
  int budget;
  const std::vector<int>* minimumSums;
};

int countSums(SumSet sums) {
  return std::popcount(static_cast<uint64_t>(sums)) + std::popcount(static_cast<uint64_t>(sums >> 64));
}

SumSet sumsUpTo(int last) {
  return (static_cast<SumSet>(1) << (last + 1)) - 1;
}

VertexSet neighbours(SumSet sums, int vertex) {
  return static_cast<VertexSet>(sums >> vertex) & ~(VertexSet{1} << vertex);
}

bool hasIndependentSet(SumSet sums, VertexSet candidates, int wanted) {
  while (true) {
    if (wanted <= 0) return true;
    const int available = std::popcount(candidates);
    if (available < wanted) return false;
    int branchVertex = -1;
    int branchDegree = -1;
    int degreeTotal = 0;
    bool reduced = false;
    for (VertexSet rest = candidates; rest; rest &= rest - 1) {
      const int vertex = std::countr_zero(rest);
      const int degree = std::popcount(neighbours(sums, vertex) & candidates);
      if (degree <= 1) {
        candidates &= ~(neighbours(sums, vertex) | (VertexSet{1} << vertex));
        --wanted;
        reduced = true;
        break;
      }
      degreeTotal += degree;
      if (degree > branchDegree) {
        branchDegree = degree;
        branchVertex = vertex;
      }
    }
    if (reduced) continue;
    if (branchDegree == 2 && available >= 3 * wanted) return true;
    const VertexSet withoutBranch = candidates & ~(VertexSet{1} << branchVertex);
    if (hasIndependentSet(sums, withoutBranch & ~neighbours(sums, branchVertex), wanted - 1)) return true;
    candidates = withoutBranch;
  }
}

bool violatesWindow(const Problem& problem, SumSet sums, int lastVertex) {
  const auto& minimum = *problem.minimumSums;
  for (int first = 1; first < lastVertex; ++first) {
    const int length = lastVertex - first + 1;
    if (length >= problem.vertices) continue;
    if (minimum[length] == 0) break;
    if (countSums(sums >> (2 * first + 1)) < minimum[length]) return true;
  }
  return false;
}

bool violatesPrefix(const Problem& problem, SumSet sums, int lastVertex) {
  const auto& minimum = *problem.minimumSums;
  for (int first = std::max(2, lastVertex - 1); first <= lastVertex; ++first) {
    const int remaining = problem.vertices - first + 1;
    if (countSums(sums & sumsUpTo(2 * first)) > problem.budget - minimum[remaining]) return true;
  }
  return false;
}

bool violatesReflection(const Problem& problem, SumSet sums, int lastDecided) {
  const int middle = problem.vertices + 1;
  if (lastDecided < middle) return 2 * countSums(sums) > problem.budget;
  const int low = countSums(sums & sumsUpTo(middle - 1));
  const int centre = static_cast<int>((sums >> middle) & 1);
  return 2 * low + centre > problem.budget;
}

bool admissible(const Problem& problem, SumSet sums, int lastVertex) {
  if (countSums(sums) > problem.budget) return false;
  if (violatesReflection(problem, sums, 2 * lastVertex - 1)) return false;
  if (violatesPrefix(problem, sums, lastVertex)) return false;
  if (violatesWindow(problem, sums, lastVertex)) return false;
  const VertexSet earlier = ((VertexSet{1} << lastVertex) - 1) & ~VertexSet{1};
  return !hasIndependentSet(sums, earlier & ~neighbours(sums, lastVertex), problem.independence);
}

std::vector<SumSet> children(const Problem& problem, SumSet sums, int nextVertex) {
  std::vector<SumSet> result;
  for (int choice = 0; choice < 4; ++choice) {
    if (nextVertex == 2 && (choice & 1)) continue;
    const SumSet extended = sums | (static_cast<SumSet>(choice) << (2 * nextVertex - 2));
    if (admissible(problem, extended, nextVertex)) result.push_back(extended);
  }
  return result;
}

struct Outcome {
  bool found = false;
  SumSet witness = 0;
  uint64_t nodes = 0;
};

void descend(const Problem& problem, SumSet sums, int lastVertex, std::atomic<bool>& stop, Outcome& local) {
  if (stop.load(std::memory_order_relaxed)) return;
  ++local.nodes;
  if (lastVertex == problem.vertices) {
    local.found = true;
    local.witness = sums;
    stop.store(true);
    return;
  }
  for (const SumSet child : children(problem, sums, lastVertex + 1)) descend(problem, child, lastVertex + 1, stop, local);
}

Outcome search(const Problem& problem) {
  std::vector<SumSet> frontier{0};
  int lastVertex = 1;
  Outcome total;
  while (lastVertex < problem.vertices && frontier.size() < 20000 && !frontier.empty()) {
    total.nodes += frontier.size();
    std::vector<SumSet> next;
    for (const SumSet sums : frontier)
      for (const SumSet child : children(problem, sums, lastVertex + 1)) next.push_back(child);
    frontier = std::move(next);
    ++lastVertex;
  }
  std::atomic<bool> stop{false};
#pragma omp parallel
  {
    Outcome local;
#pragma omp for schedule(dynamic, 1) nowait
    for (size_t index = 0; index < frontier.size(); ++index) descend(problem, frontier[index], lastVertex, stop, local);
#pragma omp critical
    {
      total.nodes += local.nodes;
      if (local.found && !total.found) {
        total.found = true;
        total.witness = local.witness;
      }
    }
  }
  return total;
}

std::string describe(SumSet sums) {
  std::string text;
  for (int sum = 0; sum < 127; ++sum)
    if ((sums >> sum) & 1) text += (text.empty() ? "" : ",") + std::to_string(sum);
  return text;
}

int main(int argc, char** argv) {
  if (argc != 4) {
    std::fprintf(stderr, "usage: windows <independence> <maxVertices> <valueLimit>\n");
    return 2;
  }
  const int independence = std::atoi(argv[1]);
  const int lastVertices = std::min(std::atoi(argv[2]), maxVertices);
  const int valueLimit = std::atoi(argv[3]);
  std::vector<int> minimumSums(lastVertices + 2, 0);
  int budget = 0;
  for (int vertices = independence + 1; vertices <= lastVertices; ++vertices) {
    while (true) {
      if (independence + budget > valueLimit) {
        std::printf("EXCEEDS s=%d N=%d K>=%d\n", independence, vertices, budget);
        return 0;
      }
      const auto start = std::chrono::steady_clock::now();
      const Outcome outcome = search({vertices, independence, budget, &minimumSums});
      const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
      std::printf("%s s=%d N=%d k=%d nodes=%llu seconds=%.2f T=%s\n", outcome.found ? "SAT" : "UNSAT", independence,
                  vertices, budget, static_cast<unsigned long long>(outcome.nodes), seconds, describe(outcome.witness).c_str());
      std::fflush(stdout);
      if (outcome.found) break;
      ++budget;
    }
    minimumSums[vertices] = budget;
  }
  std::printf("REACHED s=%d N=%d K=%d\n", independence, lastVertices, budget);
}

#include "second_layer.hpp"

#include <cstdlib>
#include <iostream>
#include <memory>

struct Options {
    bool preferredOnly = true;
    bool printFirstLayer = false;
    bool firstLayerOnly = false;
    bool describeBases = false;
    SecondLayerLimits limits;
};

static Graph assemble(const BaseContext& context, const AddedSets& added) {
    Graph graph = context.base;
    for (const Mask set : added.sets) graph.addVertex(set);
    return graph;
}

static void accumulate(SecondLayerCounts& total, const SecondLayerCounts& added) {
    total.examined += added.examined;
    total.withoutNeighbourhoods += added.withoutNeighbourhoods;
    total.blockedAtOnce += added.blockedAtOnce;
    total.searched += added.searched;
    total.completions += added.completions;
    total.emitted += added.emitted;
}

int main(int argumentCount, char** arguments) {
    Options options;
    for (int i = 1; i < argumentCount; ++i) {
        const std::string_view option = arguments[i];
        if (option == "--every-decomposition") options.preferredOnly = false;
        else if (option == "--print-first-layer") options.printFirstLayer = true;
        else if (option == "--describe-bases") options.describeBases = true;
        else if (option == "--four-partitions" && i + 1 < argumentCount) options.limits.fourPartitions = std::atoi(arguments[++i]);
        else if (option == "--five-partitions" && i + 1 < argumentCount) options.limits.fivePartitions = std::atoi(arguments[++i]);
        else if (option == "--first-layer-only") options.firstLayerOnly = true;
        else {
            std::cerr << "unknown option " << option << '\n';
            return 2;
        }
    }
    std::ios::sync_with_stdio(false);
    std::string line;
    std::uint64_t bases = 0;
    FirstLayerCounts total;
    SecondLayerCounts secondTotal;
    while (std::getline(std::cin, line)) {
        ++bases;
        const auto context = std::make_unique<BaseContext>(decodeGraph6(line));
        auto emitter = [](const Graph& graph) { std::cout << encodeGraph6(graph) << '\n'; };
        const auto secondLayer = std::make_unique<SecondLayer<decltype(emitter)>>(*context, options.limits, emitter);
        SecondLayer<decltype(emitter)>& second = *secondLayer;
        auto consumer = [&](const AddedSets& added) {
            if (options.printFirstLayer) std::cout << encodeGraph6(assemble(*context, added)) << '\n';
            else if (!options.firstLayerOnly) second(added);
        };
        const auto layer = std::make_unique<FirstLayer<decltype(consumer)>>(*context, options.preferredOnly, consumer);
        const FirstLayerCounts counts = layer->run();
        accumulate(secondTotal, second.counts);
        total.generated += counts.generated;
        total.accepted += counts.accepted;
        if (options.describeBases) {
            std::cerr << line << " candidates " << context->candidates.size() << " requirements " << context->requirements.size()
                      << " four " << context->fourPartitions.size() << " five " << context->fivePartitions.size() << " generated "
                      << counts.generated << " accepted " << counts.accepted << '\n';
        }
    }
    std::cout.flush();
    if (!std::cout) return 3;
    std::cerr << "bases " << bases << " generated " << total.generated << " accepted " << total.accepted << " examined " << secondTotal.examined
              << " without-neighbourhoods " << secondTotal.withoutNeighbourhoods << " blocked " << secondTotal.blockedAtOnce << " searched "
              << secondTotal.searched << " completions " << secondTotal.completions << " emitted " << secondTotal.emitted << '\n';
    return 0;
}

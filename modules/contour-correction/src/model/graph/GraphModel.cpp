#include "graph-flow/contour-correction/model/graph/GraphModel.h"

#include <graph-flow/core/OptimizationBand.h>
#include <graph-flow/core/weight/Curvature.h>
#include <graph-flow/core/weight/Seed.h>
#include <graph-flow/utils/energy.h>

#include <cmath>

#include "graph-flow/contour-correction/model/graph/weight/DataFidelity.h"
#include "graph-flow/contour-correction/model/graph/weight/Homogeneity.h"

namespace GraphFlow::ContourCorrection::Graph {
namespace {
using GraphFlow::Core::FlowGraph;
using GraphFlow::Core::NormalizationGroup;
using GraphFlow::Core::OptimizationBand;
using GraphFlow::Core::TerminalWeight;
using GraphFlow::Core::Weight::Curvature;
using GraphFlow::Core::Weight::Seed;

FlowGraph::TerminalWeightVector terminalWeights(const GraphSegInput& gfi,
                                                const OptimizationBand& band) {
  const double seedPenalty = 1000;
  const Image::DataDistribution& data = gfi.dataDistribution;

  FlowGraph::TerminalWeightVector twv;
  auto addSeed = [&](TerminalWeight::TerminalType type, const DigitalSet& ds) {
    twv.push_back(std::make_unique<Seed>(type, ds, seedPenalty));
  };

  addSeed(TerminalWeight::Source, band.innerBorder());
  addSeed(TerminalWeight::Target, band.outerBorder());
  if (gfi.dataWeightCandidate == 0) return twv;

  addSeed(TerminalWeight::Source, data.fgSeeds);
  addSeed(TerminalWeight::Target, data.bgSeeds);

  twv.push_back(std::make_unique<Weight::DataFidelity>(
      TerminalWeight::Target, data.fgCost, gfi.dataWeightCandidate));
  twv.push_back(std::make_unique<Weight::DataFidelity>(
      TerminalWeight::Source, data.bgCost, gfi.dataWeightCandidate));
  return twv;
}

FlowGraph::EdgeWeightVector edgeWeights(const GraphSegInput& gfi,
                                        const DigitalSet& segmentation) {
  FlowGraph::EdgeWeightVector ewv;
  ewv.push_back(std::make_unique<Curvature>(
      gfi.radius, gfi.h, segmentation, gfi.curvatureWeightCandidate,
      NormalizationGroup::GeometryRelated));
  ewv.push_back(std::make_unique<Weight::Homogeneity>(
      gfi.dataDistribution.segResultImg, gfi.dataWeightCandidate));
  return ewv;
}
}  // namespace

double evaluateData(double weight_coefficient, const Image::DataDistribution& data_distribution, const DigitalSet& ds) {
  double value = 0;
  for (const auto& p : ds.domain()) {
    value += ds(p) ? data_distribution.fgCost(p) : data_distribution.bgCost(p);
  }
  return weight_coefficient * value;
}

double automaticDataWeight(const Image::DataDistribution& data_distribution,
                           const DigitalSet& ds, double elasticaValue) {
  return elasticaValue / std::abs(evaluateData(1, data_distribution, ds));
}

double evaluateRegularization(const GraphSegInput& gfi, const DigitalSet& ds) {
  return GraphFlow::Utils::Energy::elastica(ds, gfi.vradius, gfi.h, gfi.alpha,
                                            gfi.curvatureWeightValidation);
}

double evaluateRegularization(const GraphSegInput& gfi, const DigitalSet& ds,
                              const DigitalSet& belMask) {
  return GraphFlow::Utils::Energy::elastica(ds, gfi.vradius, gfi.h, gfi.alpha,
                                            gfi.curvatureWeightValidation,
                                            belMask);
}

std::optional<GraphFlow::Core::Candidate> optimizeSegmentation(
    const GraphSegInput& gfi, const DigitalSet& segmentation) {
  const OptimizationBand band(segmentation, gfi.optBand);
  auto solution = band.optimize(terminalWeights(gfi, band),
                                edgeWeights(gfi, segmentation));
  if (solution->empty()) return std::nullopt;

  const double energyValue =
      evaluateData(gfi.dataWeightValidation, gfi.dataDistribution, *solution) +
      evaluateRegularization(gfi, *solution, band.points());
  return GraphFlow::Core::Candidate{std::move(solution), energyValue};
}
}  // namespace GraphFlow::ContourCorrection::Graph

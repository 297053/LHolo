// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Read-only projection cell queries used by assisted placement. Locking and
// world identity validation remain in the public Projection.cpp boundary.

#pragma once

#include "projection/ProjectionTypes.h"

#include <vector>

class BlockPos;
class Vec3;

namespace lholo::projection::detail {

struct ProjectionState;

ProjectionQuery queryProjectionCell(
    ProjectionState const& state,
    BlockPos const&        worldPosition,
    bool                   localPlacement
);

std::vector<RangeCandidate> queryMissingProjectionCells(
    ProjectionState const& state,
    Vec3 const&            center,
    float                  radius,
    bool                   localPlacement
);

// Range-destruction targets: world blocks that differ from the projection
// (wrong type/state) plus extra world blocks inside the projection's bounding
// box where the blueprint expects air. The executor still checks the actual
// world block before breaking.
std::vector<RangeCandidate> queryRangeDestroyProjectionCells(
    ProjectionState const& state,
    Vec3 const&            center,
    float                  radius
);

// Liquid fill targets: keeps the given world cells that belong to the bounding
// box of a loaded projection file (single-file sessions use the root lookup,
// independent files use every file lookup) and whose blueprint cell is not the
// same liquid. Skip that check and a designed pool would be replaced by the
// held block.
std::vector<BlockPos> filterLiquidFillCells(
    ProjectionState const&         root,
    std::vector<BlockPos> const&   cells,
    bool                           water,
    bool                           lava
);

} // namespace lholo::projection::detail

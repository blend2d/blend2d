// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_GEOMETRY_PATH_GRAPH_P_H_INCLUDED
#define BLEND2D_GEOMETRY_PATH_GRAPH_P_H_INCLUDED

#include <blend2d/axl/arena_allocator_p.h>
#include <blend2d/axl/arena_vector_p.h>
#include <blend2d/axl/span_p.h>
#include <blend2d/core/path_p.h>
#include <blend2d/geometry/snap_round_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_geometry
//! \{

namespace bl::Geometry::PathGraph {

using SnapRound::CurveRef;
using SnapRound::CurveType;
using SnapRound::kInvalidIndex;

//! Edge between two nodes, which are referred to by index.
struct Edge {
  uint32_t from;
  uint32_t to;
};

//! Incoming and outgoing edges of every node, in the order of the graph.
class AdjacencyLists {
public:
  BL_NONCOPYABLE(AdjacencyLists)

  struct Lists {
    //! Edges sorted by node.
    ArenaVector<uint32_t> edges;
    //! Index of the first edge of each node, and the end.
    ArenaVector<uint32_t> starts;

    BL_INLINE Span<const uint32_t> edges_of(uint32_t node) const noexcept {
      return Span<const uint32_t>(edges.data() + starts[node], starts[node + 1u] - starts[node]);
    }
  };

  Lists _incoming;
  Lists _outgoing;

  BL_INLINE AdjacencyLists() noexcept {}

  //! Can be called again after the edges have changed, which reuses the memory if there are not more than before.
  [[nodiscard]]
  BL_HIDDEN BLResult init(ArenaAllocator* allocator, size_t node_count, Span<const Edge> edges) noexcept;

  BL_INLINE Span<const uint32_t> incoming(uint32_t node) const noexcept { return _incoming.edges_of(node); }
  BL_INLINE Span<const uint32_t> outgoing(uint32_t node) const noexcept { return _outgoing.edges_of(node); }
};

//! Curve of an edge without its end points, which are the nodes of the edge.
struct EdgeCurve {
  CurveType type;
  //! Control points - none for lines, one for quads and conics, and two for cubics.
  BLPoint control[2];
  //! Weight of a conic, not used by other curves.
  double weight;
};

//! Nodes and edges, without what the edges look like.
//!
//! Whoever adds or removes edges has to call `update_lists()` at the end, so all functions below can rely on the lists.
class Graph {
public:
  BL_NONCOPYABLE(Graph)

  ArenaVector<BLPoint> nodes;
  ArenaVector<Edge> edges;
  //! Edges of each node, only valid after `update_lists()`.
  AdjacencyLists lists;

  BL_INLINE Graph() noexcept {}

  [[nodiscard]]
  BL_INLINE BLResult update_lists(ArenaAllocator* allocator) noexcept { return lists.init(allocator, nodes.size(), edges.as_span()); }
};

//! Graph that the sweep creates, where every edge refers to a part of an input curve.
class RefGraph : public Graph {
public:
  //! One for each edge.
  ArenaVector<CurveRef> refs;

  //! All figures are closed, so there are never more nodes than edges.
  [[nodiscard]]
  BL_INLINE BLResult reserve(ArenaAllocator* allocator, size_t edge_count) noexcept {
    BL_PROPAGATE(nodes.reserve(allocator, edge_count));
    BL_PROPAGATE(edges.reserve(allocator, edge_count));
    return refs.reserve(allocator, edge_count);
  }

  [[nodiscard]]
  BL_INLINE BLResult add_edge(ArenaAllocator* allocator, uint32_t from, uint32_t to, const CurveRef& ref) noexcept {
    BL_PROPAGATE(edges.append(allocator, Edge{from, to}));
    return refs.append(allocator, ref);
  }
};

//! Graph of a path, where every edge is a curve.
class CurveGraph : public Graph {
public:
  //! One for each edge.
  ArenaVector<EdgeCurve> curves;
};

//! Removes thin regions and gaps between the outlines of both paths. They are left over where outlines almost overlap, as
//! those cross many times.
//!
//! A sliver is a loop of two sides, one from each path. A side is a chain of edges from one path, without other edges at
//! the nodes between them:
//!
//! ```
//!              side of a -->
//!            .---------------.
//!   --->----o                 o---->---
//!            '---------------'
//!              <-- side of b
//! ```
//!
//! Without the sliver, both nodes lose one edge in and one out, so the figures of the rest stay closed.
//!
//! Two sides are a sliver if all of these are true:
//!
//!   1. They come from different paths, and one goes back from the end of the other one to its start.
//!   2. The loop is a gap, if `only_gaps` is true.
//!   3. Every point of each side is close to the other side, in the same order. So the width counts, but not the length or
//!      the bounding box.
//!
//! "Close" is the smallest of these, for all edges of both sides:
//!
//!   - `SnapRound::kMaxSliverWidth`, `pixel_size` is the size of the grid.
//!   - 1/16 of the size of the input figure that the edge comes from. Otherwise the whole result of tiny figures could be a
//!     sliver.
//!
//! Without a sliver, the edges next to it can become a single side, which may be part of another sliver. So this repeats
//! until there are none left. Usually takes O(E log E) for E edges, as few sides meet at a node and few rounds are needed.
//!
//! These are kept:
//!
//!   - Thin parts of a single path, as someone may have drawn them.
//!   - Regions that are not thin compared to the figures they come from.
//!   - All regions if `only_gaps` is true, which it is for unions.
//!   - Thin loops with more than two sides.
[[nodiscard]]
BL_HIDDEN BLResult remove_slivers(ArenaAllocator* allocator, RefGraph& graph, const SnapRound::EdgeStore& store, double pixel_size, bool only_gaps) noexcept;

//! Replaces the edges of `src` by as few parts of the curves in `store` as possible, and adds them to `dst`.
//!
//! Joins edges that come from the same curve. Where the outlines of both paths almost overlap, the result switches
//! between them all the time, so edges of one path are also joined with those of the other if they are close enough.
//! Then moves corners from the grid to where the curves meet, `pixel_size` is the size of the grid.
[[nodiscard]]
BL_HIDDEN BLResult stitch_graph(ArenaAllocator* allocator, CurveGraph& dst, const RefGraph& src, const SnapRound::EdgeStore& store, double pixel_size) noexcept;

//! Splits a graph into figures that together have every edge once, and appends them to `dst`.
//!
//! All figures are closed if every node has as many incoming as outgoing edges. They can touch, but don't cross each
//! other.
[[nodiscard]]
BL_HIDDEN BLResult append_graph_to_path(ArenaAllocator* allocator, BLPathCore* dst, const CurveGraph& graph) noexcept;

} // {bl::Geometry::PathGraph}

//! \}
//! \endcond

#endif // BLEND2D_GEOMETRY_PATH_GRAPH_P_H_INCLUDED

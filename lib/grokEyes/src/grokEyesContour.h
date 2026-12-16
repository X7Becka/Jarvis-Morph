#pragma once

#include <math.h>
#include <stdint.h>

namespace grok_eyes {
constexpr uint8_t kSourcePoints = 24;
constexpr uint8_t kQuadrantPoints = 12;
constexpr uint8_t kContourPoints = 4 * kQuadrantPoints;

// Canonical clockwise contour: 0=top, 12=right, 24=bottom, 36=left.
// The source assets have at most 11 edges between adjacent cardinal extrema.
// Subdivide their edges to 12 per quadrant, retaining EVERY original vertex.
// This changes correspondence, never the settled silhouette. A cyclic shift
// alone cannot fix a long upper edge being paired with a long side edge.
inline void alignContour(const float (&source)[kSourcePoints][2],
                         float (&out)[kContourPoints][2]) {
  float area = 0;
  for (uint8_t i = 0; i < kSourcePoints; ++i) {
    const uint8_t next = (i + 1) % kSourcePoints;
    area += source[i][0] * source[next][1] - source[next][0] * source[i][1];
  }
  const int step = area < 0 ? -1 : 1; // clockwise in screen coordinates
  uint8_t anchors[4] = {};
  for (uint8_t side = 0; side < 4; ++side) {
    const uint8_t axis = side % 2 == 0 ? 1 : 0;
    const float sign = side == 0 || side == 3 ? -1.0f : 1.0f;
    for (uint8_t i = 1; i < kSourcePoints; ++i) {
      const float value = source[i][axis] * sign;
      const float best = source[anchors[side]][axis] * sign;
      // Resolve flat extrema geometrically, independently of path start and
      // winding. Choose the first endpoint encountered clockwise on that side.
      const float tieSign = side < 2 ? -1.0f : 1.0f;
      if (value > best || (value == best &&
          source[i][1 - axis] * tieSign > source[anchors[side]][1 - axis] * tieSign))
        anchors[side] = i;
    }
  }

  for (uint8_t side = 0; side < 4; ++side) {
    uint8_t vertices[kSourcePoints + 1], pieces[kSourcePoints];
    float lengths[kSourcePoints];
    uint8_t edges = 0;
    vertices[0] = anchors[side];
    while (vertices[edges] != anchors[(side + 1) % 4] && edges < kSourcePoints) {
      const uint8_t next = (vertices[edges] + kSourcePoints + step) % kSourcePoints;
      vertices[edges + 1] = next;
      const float dx = source[next][0] - source[vertices[edges]][0];
      const float dy = source[next][1] - source[vertices[edges]][1];
      lengths[edges] = sqrtf(dx * dx + dy * dy);
      pieces[edges++] = 1;
    }
    uint8_t output = side * kQuadrantPoints;
    if (!edges) {
      for (uint8_t i = 0; i < kQuadrantPoints; ++i, ++output)
        for (uint8_t axis = 0; axis < 2; ++axis) out[output][axis] = source[vertices[0]][axis];
      continue;
    }
    if (edges > kQuadrantPoints) {
      // Defensive fallback for future assets. Current assets never need this
      // branch (validated by the host tests); still keep cardinal alignment.
      float total = 0;
      for (uint8_t e = 0; e < edges; ++e) total += lengths[e];
      uint8_t edge = 0;
      float start = 0;
      for (uint8_t i = 0; i < kQuadrantPoints; ++i, ++output) {
        const float distance = total * i / kQuadrantPoints;
        while (edge + 1 < edges && start + lengths[edge] < distance)
          start += lengths[edge++];
        const float t = lengths[edge] ? (distance - start) / lengths[edge] : 0;
        for (uint8_t axis = 0; axis < 2; ++axis)
          out[output][axis] = source[vertices[edge]][axis] + t *
              (source[vertices[edge + 1]][axis] - source[vertices[edge]][axis]);
      }
      continue;
    }
    for (uint8_t count = edges; count < kQuadrantPoints; ++count) {
      uint8_t longest = 0;
      for (uint8_t e = 1; e < edges; ++e)
        if (lengths[e] / pieces[e] > lengths[longest] / pieces[longest]) longest = e;
      ++pieces[longest];
    }
    for (uint8_t e = 0; e < edges; ++e) {
      for (uint8_t part = 0; part < pieces[e]; ++part, ++output) {
        const float t = (float)part / pieces[e];
        for (uint8_t axis = 0; axis < 2; ++axis)
          out[output][axis] = source[vertices[e]][axis] + t *
              (source[vertices[e + 1]][axis] - source[vertices[e]][axis]);
      }
    }
  }
}
} // namespace grok_eyes

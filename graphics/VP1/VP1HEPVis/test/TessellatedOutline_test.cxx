// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
// Capture GL submissions and compare the same unique boundary edges in both paths.
#include "VP1HEPVis/nodes/SoTessellated.h"
#include <Inventor/SoDB.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoIndexedFaceSet.h>
#include <Inventor/nodes/SoIndexedLineSet.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoVertexProperty.h>
#include <GL/gl.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

namespace {
using Triangle = std::array<SbVec3f, 3>;
using Edge = std::array<SbVec3f, 2>;
struct Draw { GLenum mode; std::vector<SbVec3f> vertices; };
std::vector<Draw> draws;
unsigned failures = 0;
void check(bool condition, const char* message)
{
  if (!condition) { ++failures; std::cerr << message << '\n'; }
}
class TestShape : public SoTessellated {
public:
  void submit(SoGLRenderAction& action) { generatePrimitives(&action); }
};

void checkEdges(const std::vector<Edge>& actual, const std::vector<Edge>& expected)
{
  check(actual.size() == expected.size(), "Incorrect number of unique boundary edges");
  for (const auto& edge : expected) {
    const auto count = std::count_if(actual.begin(), actual.end(), [&](const Edge& candidate) {
      return (candidate[0] == edge[0] && candidate[1] == edge[1]) ||
             (candidate[0] == edge[1] && candidate[1] == edge[0]);
    });
    check(count == 1, "Boundary edge is missing or drawn more than once");
  }
}

std::vector<Edge> checkDirect(TestShape& shape, const std::vector<Triangle>& triangles,
                              const std::vector<Edge>& expected, bool edges)
{
  draws.clear();
  SoGLRenderAction action{SbViewportRegion(16, 16)};
  shape.submit(action);
  check(!draws.empty() && draws.front().mode == GL_TRIANGLES, "Missing filled-face submission");
  if (draws.empty()) return {};
  const auto& faces = draws.front().vertices;
  check(faces.size() == 3 * triangles.size(), "Filled-face vertex count changed");
  if (faces.size() == 3 * triangles.size()) {
    for (std::size_t i = 0; i < triangles.size(); ++i)
      for (std::size_t j = 0; j < 3; ++j)
        check(faces[3 * i + j] == triangles[i][j], "Filled-face coordinates changed");
  }
  check(draws.size() == (edges ? 2u : 1u), "Outlines must use one GL batch when enabled");
  std::vector<Edge> actual;
  for (std::size_t i = 1; i < draws.size(); ++i) {
    const auto& outline = draws[i];
    check(outline.mode == GL_LINES, "Outlines must use independent GL_LINES segments");
    // Decode old line strips too, so a regression reports duplicate/diagonal edges.
    const std::size_t step = outline.mode == GL_LINE_STRIP ? 1 : 2;
    for (std::size_t j = 0; j + 1 < outline.vertices.size(); j += step)
      actual.push_back({outline.vertices[j], outline.vertices[j + 1]});
    if (outline.mode == GL_LINES)
      check(outline.vertices.size() % 2 == 0, "Unpaired outline vertex");
  }
  checkEdges(actual, edges ? expected : std::vector<Edge>{});
  return actual;
}

std::vector<Edge> checkAlternate(TestShape& shape, const std::vector<Triangle>& triangles,
                                 const std::vector<Edge>& expected, bool edges)
{
  shape.generateAlternateRep();
  auto* node = shape.alternateRep.getValue();
  check(node && node->isOfType(SoSeparator::getClassTypeId()), "Missing alternate representation");
  if (!node || !node->isOfType(SoSeparator::getClassTypeId())) return {};
  auto* separator = static_cast<SoSeparator*>(node);
  check(separator->getNumChildren() == (edges ? 2 : 1), "Incorrect alternate outline visibility");
  if (separator->getNumChildren() < 1) return {};
  auto* faceNode = separator->getChild(0);
  check(faceNode->isOfType(SoIndexedFaceSet::getClassTypeId()), "Missing alternate faces");
  if (faceNode->isOfType(SoIndexedFaceSet::getClassTypeId())) {
    auto* faces = static_cast<SoIndexedFaceSet*>(faceNode);
    check(faces->coordIndex.getNum() == int(4 * triangles.size()), "Alternate face count changed");
  }
  if (!edges || separator->getNumChildren() < 2) return {};
  auto* lineNode = separator->getChild(1);
  check(lineNode->isOfType(SoIndexedLineSet::getClassTypeId()), "Missing alternate outlines");
  if (!lineNode->isOfType(SoIndexedLineSet::getClassTypeId())) return {};
  auto* lines = static_cast<SoIndexedLineSet*>(lineNode);
  auto* properties = lines->vertexProperty.getValue();
  check(properties && properties->isOfType(SoVertexProperty::getClassTypeId()), "Missing outline vertices");
  if (!properties || !properties->isOfType(SoVertexProperty::getClassTypeId())) return {};
  auto* vertices = static_cast<SoVertexProperty*>(properties);
  check(vertices->vertex.getNum() == int(2 * expected.size()), "Incorrect alternate outline vertex count");
  check(lines->coordIndex.getNum() == int(3 * expected.size()), "Incorrect alternate outline index count");
  std::vector<Edge> actual;
  int previous = -1;
  for (int i = 0; i < lines->coordIndex.getNum(); ++i) {
    const int index = lines->coordIndex[i];
    if (index == SO_END_LINE_INDEX) { previous = -1; continue; }
    check(index >= 0 && index < vertices->vertex.getNum(), "Invalid outline vertex index");
    if (index < 0 || index >= vertices->vertex.getNum()) { previous = -1; continue; }
    if (previous >= 0) actual.push_back({vertices->vertex[previous], vertices->vertex[index]});
    previous = index;
  }
  check(previous == -1, "Missing final outline separator");
  checkEdges(actual, expected);
  return actual;
}

void verify(TestShape& shape, const std::vector<Triangle>& triangles, const std::vector<Edge>& expected)
{
  for (bool enabled : {true, true, false, true}) {
    shape.drawEdgeLines = enabled;
    // Export first, including immediately after mutation: it must build its own cache.
    const auto alternate = checkAlternate(shape, triangles, expected, enabled);
    const auto direct = checkDirect(shape, triangles, expected, enabled);
    checkEdges(direct, alternate);
  }
}
void addTriangle(TestShape& shape, const Triangle& triangle)
{
  const auto& a = triangle[0]; const auto& b = triangle[1]; const auto& c = triangle[2];
  shape.addTriangularFacet(a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
}
void addQuad(TestShape& shape, const SbVec3f& a, const SbVec3f& b, const SbVec3f& c, const SbVec3f& d)
{
  shape.addQuadrangularFacet(a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2], d[0], d[1], d[2]);
}

void disjointTriangles(unsigned count)
{
  auto* shape = new TestShape; shape->ref();
  std::vector<Triangle> triangles;
  std::vector<Edge> expected;
  for (unsigned i = 0; i < count; ++i) {
    const float x = 2.f * i;
    const Triangle triangle{SbVec3f(x, 0, 0), SbVec3f(x + 1, 0, 0), SbVec3f(x, 1, 0)};
    triangles.push_back(triangle); addTriangle(*shape, triangle);
    expected.push_back({triangle[0], triangle[1]});
    expected.push_back({triangle[1], triangle[2]});
    expected.push_back({triangle[2], triangle[0]});
  }
  shape->finalize(); verify(*shape, triangles, expected); shape->unref();
}

void sharedTrianglesAndMutation()
{
  const SbVec3f a(0, 0, 0), b(1, 0, 0), c(1, 1, 0), d(0, 1, 0), top(0, 0, 1);
  auto* shape = new TestShape; shape->ref();
  addTriangle(*shape, {a, b, c}); shape->finalize();
  verify(*shape, {{a, b, c}}, {{a, b}, {b, c}, {c, a}});
  addTriangle(*shape, {c, d, a});
  check(shape->alternateRep.getValue() == nullptr, "Facet addition must invalidate exported geometry");
  // No finalize here: both outline paths must invalidate and rebuild their lazy cache.
  verify(*shape, {{a, b, c}, {c, d, a}}, {{a, b}, {b, c}, {c, a}, {c, d}, {d, a}});
  // Keep a real crease, even though two noncoplanar faces share the edge in opposite directions.
  addTriangle(*shape, {b, a, top}); shape->finalize();
  verify(*shape, {{a, b, c}, {c, d, a}, {b, a, top}},
         {{a, b}, {b, c}, {c, a}, {c, d}, {d, a}, {a, top}, {top, b}});
  shape->unref();
}

void quadranglesAndMixedFacets()
{
  const SbVec3f a(0, 0, 0), b(1, 0, 0), c(1, 1, 0), d(0, 1, 0), e(2, 0, 0), f(2, 1, 0);
  auto* shape = new TestShape; shape->ref();
  addQuad(*shape, a, b, c, d); shape->finalize();
  verify(*shape, {{a, b, c}, {c, d, a}}, {{a, b}, {b, c}, {c, d}, {d, a}});
  addQuad(*shape, b, e, f, c); shape->finalize();
  const std::vector<Triangle> triangles{{a, b, c}, {c, d, a}, {b, e, f}, {f, c, b}};
  const std::vector<Edge> edges{{a, b}, {b, c}, {c, d}, {d, a}, {b, e}, {e, f}, {f, c}};
  verify(*shape, triangles, edges);
  // A separately supplied triangle may intentionally use a quad's diagonal: retain it once.
  addTriangle(*shape, {a, c, d}); shape->finalize();
  auto mixedTriangles = triangles; mixedTriangles.push_back({a, c, d});
  auto mixedEdges = edges; mixedEdges.push_back({a, c});
  verify(*shape, mixedTriangles, mixedEdges);
  shape->unref();
}

void defaultShape()
{
  const SbVec3f a(-100, -100, 0), b(100, -100, 0), c(100, 100, 0), d(-100, 100, 0), top(0, 0, 100);
  auto* shape = new TestShape; shape->ref();
  // Default-point generation must record facet boundaries too, without explicit finalization.
  verify(*shape, {{a, b, top}, {b, c, top}, {c, d, top}, {d, a, top}, {a, d, c}, {c, b, a}},
         {{a, b}, {b, c}, {c, d}, {d, a}, {a, top}, {b, top}, {c, top}, {d, top}});
  shape->unref();
}

void nearbyEdgesStaySeparate()
{
  const SbVec3f a(0, 0, 0), b(1, 0, 0), c(0, 1, 0);
  const SbVec3f d(0, 0, .000001f), e(1, 0, .000001f), f(0, 1, .000001f);
  auto* shape = new TestShape; shape->ref();
  addTriangle(*shape, {a, b, c}); addTriangle(*shape, {d, e, f}); shape->finalize();
  verify(*shape, {{a, b, c}, {d, e, f}}, {{a, b}, {b, c}, {c, a}, {d, e}, {e, f}, {f, d}});
  shape->unref();
}

}

extern "C" void glBegin(GLenum mode) { draws.push_back({mode, {}}); }
extern "C" void glEnd() {}
extern "C" void glVertex3fv(const GLfloat* vertex) {
  check(!draws.empty(), "Vertex submitted outside a primitive");
  if (!draws.empty()) draws.back().vertices.emplace_back(vertex);
}
extern "C" void glNormal3fv(const GLfloat*) {}
extern "C" void glPushAttrib(GLbitfield) {}
extern "C" void glPopAttrib() {}
extern "C" void glDisable(GLenum) {}

int main()
{
  SoDB::init(); SoTessellated::initClass();
  for (unsigned count : {1u, 2u, 3u}) disjointTriangles(count);
  sharedTrianglesAndMutation(); quadranglesAndMixedFacets(); nearbyEdgesStaySeparate(); defaultShape();
  std::cout << "Tessellated outline failures: " << failures << '\n';
  return failures ? 1 : 0;
}

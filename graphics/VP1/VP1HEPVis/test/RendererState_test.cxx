// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
// Linux symbol interposition audits the actual shared-library renderer calls.
// Callback/picking cases need no GL context. GLX cases are optional unless
// VP1_REQUIRE_GL_TESTS is set, and use an unmapped window.
#include <X11/Xlib.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <dlfcn.h>
#include <Inventor/SoDB.h>
#include <Inventor/misc/SoChildList.h>
#include <Inventor/actions/SoCallbackAction.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/actions/SoRayPickAction.h>
#include <Inventor/actions/SoGetPrimitiveCountAction.h>
#include <Inventor/SoPickedPoint.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/SoPrimitiveVertex.h>
#include "VP1HEPVis/nodes/SoPcons.h"
#include "VP1HEPVis/nodes/SoTessellated.h"
#include "VP1HEPVis/nodes/SoPolyhedron.h"
#include "VP1HEPVis/nodes/SoOutlineColour.h"
#include "VP1HEPVis/SbPolyhedron.h"
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <iostream>

namespace Audit {
enum Mode { Idle, NonRender, Render };
Mode mode = Idle;
unsigned queries = 0, unexpected = 0, failures = 0, lineDraws = 0;
bool lighting = false, blending = false, outlineLighting = false;
bool checkLines = true, validate = true;
template<class Function> Function original(const char* name) {
  auto fn = reinterpret_cast<Function>(dlsym(RTLD_NEXT, name));
  if (!fn) { std::cerr << "Missing GL entry point: " << name << '\n'; std::exit(2); }
  return fn;
}
GLboolean enabled(GLenum flag) {
  static auto fn = original<GLboolean(*)(GLenum)>("glIsEnabled");
  return fn(flag);
}
void check(bool condition, const char* description) {
  if (!condition) { ++failures; std::cerr << description << '\n'; }
}
}

extern "C" GLboolean glIsEnabled(GLenum flag) {
  if (Audit::mode != Audit::Idle) ++Audit::queries;
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return GL_FALSE; }
  return Audit::enabled(flag);
}
extern "C" void glBegin(GLenum kind) {
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; }
  if (Audit::mode == Audit::Render && (kind == GL_LINES || kind == GL_LINE_STRIP)) {
    ++Audit::lineDraws;
    if (Audit::checkLines) {
      Audit::check(bool(Audit::enabled(GL_LIGHTING)) == Audit::outlineLighting, "Incorrect outline lighting");
      Audit::check(!Audit::enabled(GL_BLEND), "Outlines must disable blending");
    }
  }
  static auto fn = Audit::original<void(*)(GLenum)>("glBegin"); fn(kind);
}
#define WRAP_VOID(NAME, TYPE, ARG) \
extern "C" void NAME(TYPE value) { \
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; } \
  static auto fn = Audit::original<void(*)(TYPE)>(#NAME); fn(ARG); \
}
WRAP_VOID(glEnable, GLenum, value)
WRAP_VOID(glDisable, GLenum, value)
WRAP_VOID(glEnableClientState, GLenum, value)
WRAP_VOID(glDisableClientState, GLenum, value)
WRAP_VOID(glPushAttrib, GLbitfield, value)
WRAP_VOID(glVertex3fv, const GLfloat*, value)
WRAP_VOID(glNormal3fv, const GLfloat*, value)
#undef WRAP_VOID
extern "C" void glVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* pointer) {
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; }
  static auto fn = Audit::original<void(*)(GLint,GLenum,GLsizei,const GLvoid*)>("glVertexPointer");
  fn(size,type,stride,pointer);
}
extern "C" void glNormalPointer(GLenum type, GLsizei stride, const GLvoid* pointer) {
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; }
  static auto fn = Audit::original<void(*)(GLenum,GLsizei,const GLvoid*)>("glNormalPointer");
  fn(type,stride,pointer);
}
extern "C" void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; }
  static auto fn = Audit::original<void(*)(GLenum,GLint,GLsizei)>("glDrawArrays");
  fn(mode,first,count);
}
extern "C" void glVertex3f(GLfloat x, GLfloat y, GLfloat z) {
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; }
  static auto fn = Audit::original<void(*)(GLfloat,GLfloat,GLfloat)>("glVertex3f"); fn(x,y,z);
}
#define WRAP_EMPTY(NAME) \
extern "C" void NAME() { \
  if (Audit::mode == Audit::NonRender) { ++Audit::unexpected; return; } \
  static auto fn = Audit::original<void(*)()>(#NAME); fn(); \
}
WRAP_EMPTY(glEnd)
WRAP_EMPTY(glPopAttrib)
#undef WRAP_EMPTY

template<class Shape> class CheckedShape : public Shape {
public:
  using Shape::Shape;
private:
  void generatePrimitives(SoAction* action) override {
    const auto previous = Audit::mode;
    const bool rendering = action->isOfType(SoGLRenderAction::getClassTypeId());
    if (rendering) {
      Audit::lighting ? glEnable(GL_LIGHTING) : glDisable(GL_LIGHTING);
      Audit::blending ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
    }
    Audit::mode = rendering ? Audit::Render : Audit::NonRender;
    Shape::generatePrimitives(action);
    Audit::mode = previous;
    if (rendering && Audit::validate) {
      Audit::check(bool(Audit::enabled(GL_LIGHTING)) == Audit::lighting, "Lighting state was not restored");
      Audit::check(bool(Audit::enabled(GL_BLEND)) == Audit::blending, "Blend state was not restored");
    }
  }
};
static void triangle(void* count, SoCallbackAction*, const SoPrimitiveVertex*,
                     const SoPrimitiveVertex*, const SoPrimitiveVertex*) {
  ++*static_cast<unsigned*>(count);
}
static void checkPrimitives(SoShape* shape, unsigned expectedTriangles = 0) {
  const unsigned before = Audit::unexpected;
  unsigned triangles = 0;
  SoCallbackAction callback;
  callback.addTriangleCallback(SoShape::getClassTypeId(), triangle, &triangles);
  callback.apply(shape);
  Audit::check(triangles > 0, "Callback traversal emitted no triangles");
  if (expectedTriangles)
    Audit::check(triangles == expectedTriangles, "Incorrect callback triangle count");
  SoGetPrimitiveCountAction count;
  count.setCanApproximate(FALSE);
  count.apply(shape);
  Audit::check(count.getTriangleCount() == int(triangles), "Primitive count disagrees with callbacks");
  SoRayPickAction pick{SbViewportRegion(16,16)};
  pick.setRay(SbVec3f(.5f,.3f,3.f), SbVec3f(0,0,-1));
  pick.apply(shape);
  Audit::check(pick.getPickedPoint() != nullptr, "Picking failed");
  if (expectedTriangles == 12 && pick.getPickedPoint())
    Audit::check(std::abs(pick.getPickedPoint()->getPoint()[2] - 1.f) < 1.e-5f,
                 "Polyhedron box pick point changed");
  Audit::check(Audit::unexpected == before, "Non-render traversal called OpenGL");
}
int main() {
  SoDB::init(); SoPcons::initClass(); SoTessellated::initClass();
  SoPolyhedron::initClass(); SoOutlineColour::initClass();
  auto* root = new SoSeparator; root->ref(); root->renderCaching = SoSeparator::OFF;
  auto* polycone = new CheckedShape<SoPcons>; polycone->ref();
  const float inner[]{.2f,.25f,.3f}, outer[]{.8f,1.f,.9f}, z[]{-1.f,0.f,1.f};
  polycone->fRmin.setValues(0,3,inner); polycone->fRmax.setValues(0,3,outer); polycone->fDz.setValues(0,3,z);
  auto* tessellated = new CheckedShape<SoTessellated>; tessellated->ref();
  tessellated->addTriangularFacet(-1,-1,0, 1,-1,0, 1,1,0);
  tessellated->addTriangularFacet(-1,-1,0, 1,1,0, -1,1,0);
  tessellated->finalize();
  auto* polyhedron = new CheckedShape<SoPolyhedron>(SbPolyhedronBox(1.,1.,1.)); polyhedron->ref();
  // A pointed cone includes triangular side facets as well as a polygonal cap.
  auto* cone = new CheckedShape<SoPolyhedron>(SbPolyhedronCons(0.,1.,0.,0.,1.,0.,6.2831853)); cone->ref();
  checkPrimitives(polyhedron, 12);
  checkPrimitives(cone);
  for (bool edges : {false,true}) {
    polycone->drawEdgeLines = edges; tessellated->drawEdgeLines = edges;
    for (float angle : {6.2831853f,3.14159265f}) { polycone->fDPhi=angle; checkPrimitives(polycone); }
    checkPrimitives(tessellated);
  }
  Audit::check(Audit::queries == 0, "Primitive traversal queried GL state");
  std::cout << "Callback/picking checks: " << Audit::queries << " GL queries, " << Audit::unexpected << " raw GL calls\n";
  Display* display = std::getenv("DISPLAY") ? XOpenDisplay(nullptr) : nullptr;
  if (!display) {
    std::cout << "GLX checks skipped: no usable DISPLAY (callback/picking tests still ran).\n";
    if (std::getenv("VP1_REQUIRE_GL_TESTS")) ++Audit::failures;
  } else {
    int attrs[]{GLX_RGBA,None};
    XVisualInfo* visual = glXChooseVisual(display,DefaultScreen(display),attrs);
    GLXContext context = visual ? glXCreateContext(display,visual,nullptr,False) : nullptr;
    if (!context) { std::cerr << "Cannot create GLX context\n"; return 2; }
    Colormap map = XCreateColormap(display,RootWindow(display,visual->screen),visual->visual,AllocNone);
    XSetWindowAttributes attr{}; attr.colormap=map;
    Window window = XCreateWindow(display,RootWindow(display,visual->screen),0,0,16,16,0,
      visual->depth,InputOutput,visual->visual,CWColormap,&attr);
    if (!glXMakeCurrent(display,window,context)) return 2;
    {
      SoGLRenderAction render{SbViewportRegion(16,16)};
      for (int shape=0; shape<4; ++shape) {
        root->removeAllChildren();
        auto* outline = new SoOutlineColour;
        root->addChild(outline);
        root->addChild(shape == 3 ? static_cast<SoNode*>(polyhedron) :
                       shape == 2 ? static_cast<SoNode*>(tessellated) : polycone);
        polycone->fDPhi = shape == 1 ? 3.14159265f : 6.2831853f;
        for (bool edges : {false,true}) for (bool force : {false,true})
          for (bool lighting : {false,true}) for (bool blend : {false,true}) {
            polycone->drawEdgeLines=edges; tessellated->drawEdgeLines=edges;
            tessellated->forceEdgeLinesInBaseColour=force;
            outline->enabled=edges;
            Audit::lighting=lighting; Audit::blending=blend;
            Audit::outlineLighting=shape == 2 && !force && lighting;
            const unsigned queries=Audit::queries, lines=Audit::lineDraws;
            render.apply(root);
            Audit::check(Audit::queries == queries, "Renderer queried GL state");
            Audit::check(edges ? Audit::lineDraws>lines : Audit::lineDraws==lines, "Incorrect outline enable behaviour");
            Audit::check(glGetError() == GL_NO_ERROR, "Renderer generated a GL error");
          }
      }
      // Diagnostic timings, not pass/fail thresholds. Disable test readbacks
      // so measurements contain renderer work rather than assertion latency.
      Audit::checkLines=false; Audit::validate=false;
      for (int shape=0; shape<2; ++shape) {
        root->removeAllChildren(); root->addChild(shape ? static_cast<SoNode*>(tessellated) : polycone);
        polycone->drawEdgeLines=true; tessellated->drawEdgeLines=true;
        // CheckedShape also verifies state; suppress those extra reads for timing.
        glFinish(); const auto start=std::chrono::steady_clock::now();
        for (int i=0;i<10;++i) render.apply(root);
        glFinish();
        std::cout << (shape ? "Tessellated" : "Polycone") << ": 10 uncached redraws = "
          << std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count() << " s\n";
      }
    }
    glXMakeCurrent(display,None,nullptr); glXDestroyContext(display,context);
    XDestroyWindow(display,window); XFreeColormap(display,map); XFree(visual); XCloseDisplay(display);
  }
  root->unref(); polycone->unref(); tessellated->unref(); polyhedron->unref(); cone->unref();
  std::cout << "Renderer state failures: " << Audit::failures << '\n';
  return Audit::failures ? 1 : 0;
}

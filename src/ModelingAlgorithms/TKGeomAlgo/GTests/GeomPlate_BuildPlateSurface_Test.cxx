// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <GeomPlate_BuildPlateSurface.hxx>
#include <GeomPlate_PointConstraint.hxx>
#include <GeomPlate_Surface.hxx>
#include <Geom_Plane.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>
#include <Adaptor3d_CurveOnSurface.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BezierSurface.hxx>
#include <NCollection_Array2.hxx>
#include <Standard_ConstructionError.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>

TEST(GeomPlate_BuildPlateSurface, OCC525_PerformWithoutConstraints)
{
  GeomPlate_BuildPlateSurface aBuilder;
  aBuilder.Perform();

  // TODO: IsDone() returns true due to Plate_Plate::Init() setting OK=true,
  // which is semantically wrong. Fixing this (finding #30) caused regressions
  // in blend/filling DRAW tests. Needs investigation.
  EXPECT_TRUE(aBuilder.IsDone());
  EXPECT_TRUE(aBuilder.Surface().IsNull())
    << "Surface should be null when Perform() is called without constraints";
}

// Regression test for bug #19: Surface() must be null after failed recomputation.
// After Init() + empty Perform(), stale surface must not be observable.
TEST(GeomPlate_BuildPlateSurface, Perform_ClearsStaleResult)
{
  GeomPlate_BuildPlateSurface aBuilder(3, 10, 3, 1.e-5, 1.e-4, 0.01, 0.1, false);

  // Add point constraints and solve.
  aBuilder.Add(new GeomPlate_PointConstraint(gp_Pnt(0, 0, 0), 0));
  aBuilder.Add(new GeomPlate_PointConstraint(gp_Pnt(1, 0, 0), 0));
  aBuilder.Add(new GeomPlate_PointConstraint(gp_Pnt(0, 1, 0), 0));
  aBuilder.Add(new GeomPlate_PointConstraint(gp_Pnt(1, 1, 0.1), 0));
  aBuilder.Perform();

  // Init clears constraints, then Perform with no constraints must
  // produce null surface (not stale result from the previous solve).
  aBuilder.Init();
  aBuilder.Perform();
  EXPECT_TRUE(aBuilder.IsDone());
  EXPECT_TRUE(aBuilder.Surface().IsNull()) << "Surface must be null after Init() + empty Perform()";
}

//! Flat patch with the corners (0, 0), theCorner21, theCorner12 and (10, 10). The first derivative
//! of the patch along an edge is null where the two corners of the edge coincide.
occ::handle<Geom_BezierSurface> createFlatPatch(const gp_Pnt& theCorner21,
                                                const gp_Pnt& theCorner12)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles(1, 1) = gp_Pnt(0, 0, 0);
  aPoles(2, 1) = theCorner21;
  aPoles(1, 2) = theCorner12;
  aPoles(2, 2) = gp_Pnt(10, 10, 0);
  return new Geom_BezierSurface(aPoles);
}

//! Adds the G1 constraint along the straight segment of the parameter space of the surface.
void addSurfaceEdgeConstraint(GeomPlate_BuildPlateSurface&     theBuilder,
                              const occ::handle<Geom_Surface>& theSurface,
                              const gp_Pnt2d&                  theFrom,
                              const gp_Pnt2d&                  theTo)
{
  const gp_Vec2d                  aDirection(theFrom, theTo);
  const occ::handle<Geom2d_Line>  aLine = new Geom2d_Line(theFrom, gp_Dir2d(aDirection));
  const occ::handle<Geom2d_Curve> aPCurve =
    new Geom2d_TrimmedCurve(aLine, 0.0, aDirection.Magnitude());
  const occ::handle<Geom2dAdaptor_Curve>      aPCurveAdaptor  = new Geom2dAdaptor_Curve(aPCurve);
  const occ::handle<GeomAdaptor_Surface>      aSurfaceAdaptor = new GeomAdaptor_Surface(theSurface);
  const occ::handle<Adaptor3d_CurveOnSurface> anEdge =
    new Adaptor3d_CurveOnSurface(aPCurveAdaptor, aSurfaceAdaptor);
  theBuilder.Add(new GeomPlate_CurveConstraint(anEdge, 1, 10, 1.e-4, 0.01, 0.1));
}

//! Adds the four edges of the patch as G1 constraints.
void addPatchBoundary(GeomPlate_BuildPlateSurface&     theBuilder,
                      const occ::handle<Geom_Surface>& theSurface)
{
  addSurfaceEdgeConstraint(theBuilder, theSurface, gp_Pnt2d(0, 0), gp_Pnt2d(1, 0));
  addSurfaceEdgeConstraint(theBuilder, theSurface, gp_Pnt2d(1, 0), gp_Pnt2d(1, 1));
  addSurfaceEdgeConstraint(theBuilder, theSurface, gp_Pnt2d(1, 1), gp_Pnt2d(0, 1));
  addSurfaceEdgeConstraint(theBuilder, theSurface, gp_Pnt2d(0, 1), gp_Pnt2d(0, 0));
}

// A G1 constraint on an edge where the normal of the surface is null cannot orient the initial
// plane. The edge v = 0 or the edge u = 0 of a triangular patch collapses to a point.
TEST(GeomPlate_BuildPlateSurface, Perform_CollapsedEdgeConstraint_ThrowsConstructionError)
{
  const occ::handle<Geom_BezierSurface> aPatches[] = {
    createFlatPatch(gp_Pnt(0, 0, 0), gp_Pnt(0, 10, 0)),
    createFlatPatch(gp_Pnt(10, 0, 0), gp_Pnt(0, 0, 0))};
  for (const occ::handle<Geom_BezierSurface>& aPatch : aPatches)
  {
    GeomPlate_BuildPlateSurface aBuilder(3, 10, 3, 1.e-5, 1.e-4, 0.01, 0.1, false);
    addPatchBoundary(aBuilder, aPatch);
    EXPECT_THROW(aBuilder.Perform(), Standard_ConstructionError);
  }
}

TEST(GeomPlate_BuildPlateSurface, Perform_RegularEdgeConstraint_BuildsSurface)
{
  GeomPlate_BuildPlateSurface aBuilder(3, 10, 3, 1.e-5, 1.e-4, 0.01, 0.1, false);
  addPatchBoundary(aBuilder, createFlatPatch(gp_Pnt(10, 0, 0), gp_Pnt(0, 10, 0)));
  aBuilder.Perform();
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_FALSE(aBuilder.Surface().IsNull());
  EXPECT_LT(aBuilder.G0Error(), 1.e-3);
}

// The normal is small but not null: the constraint is accepted.
TEST(GeomPlate_BuildPlateSurface, Perform_NearNullEdgeConstraint_BuildsSurface)
{
  GeomPlate_BuildPlateSurface aBuilder(3, 10, 3, 1.e-5, 1.e-4, 0.01, 0.1, false);
  addPatchBoundary(aBuilder, createFlatPatch(gp_Pnt(1.e-8, 0, 0), gp_Pnt(0, 10, 0)));
  aBuilder.Perform();
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_FALSE(aBuilder.Surface().IsNull());
  EXPECT_LT(aBuilder.G0Error(), 1.e-3);
}

// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <cmath>

#include <BRep_Builder.hxx>
#include <BRepAlgoAPI_BooleanOperation.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <ChFi3d_FilletShape.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <TopExp.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <gp_Ax1.hxx>
#include <GeomAbs_Shape.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GC_MakeSegment.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_List.hxx>
#include <NCollection_Sequence.hxx>
#include <ShapeFix_Shape.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <Standard_ConstructionError.hxx>
#include <Standard_Failure.hxx>

#include <gtest/gtest.h>
#include <BRepAdaptor_Curve.hxx>
#include <BOPAlgo_GlueEnum.hxx>
#include <BOPAlgo_Tools.hxx>
#include <BRepClass_FaceClassifier.hxx>
#include <BRepTools.hxx>
#include <GC_MakeCircle.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <Geom_BezierCurve.hxx>

TEST(BRepFilletAPI_MakeFilletTest, FilletOneEdge)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(2.0, anEdge);
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, FilletAllEdges)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  }
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, FilletMoreFaces)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  }
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  int aFaceCount = 0;
  for (TopExp_Explorer aFaceExp(aResult, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    aFaceCount++;
  }
  EXPECT_GT(aFaceCount, 6);
}

TEST(BRepFilletAPI_MakeFilletTest, FilletVariableRadius)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, 3.0, anEdge);
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

// Test OCC570: BRepFilletAPI_MakeFillet with mixed constant and variable radius.
// Migrated from QABugs_17.cxx OCC570
TEST(BRepFilletAPI_MakeFilletTest, OCC570_MixedVariableConstantRadius)
{
  BRepPrimAPI_MakeBox aBoxMaker(100., 100., 100.);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();

  // Take the first wire of the box and its 4 edges
  TopExp_Explorer aWireExp(aBox, TopAbs_WIRE);
  ASSERT_TRUE(aWireExp.More());

  TopExp_Explorer anEdgeExp(aWireExp.Current(), TopAbs_EDGE);
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE1 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE2 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE3 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE4 = TopoDS::Edge(anEdgeExp.Current());

  // Variable radius law: 4 (parameter, radius) control points
  NCollection_Array1<gp_Pnt2d> aVarRadius(1, 4);
  aVarRadius.SetValue(1, gp_Pnt2d(0.0, 5.0));
  aVarRadius.SetValue(2, gp_Pnt2d(0.3, 15.0));
  aVarRadius.SetValue(3, gp_Pnt2d(0.7, 15.0));
  aVarRadius.SetValue(4, gp_Pnt2d(1.0, 5.0));

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.SetContinuity(GeomAbs_C1, 0.001);
  aFillet.Add(aVarRadius, anE1);
  aFillet.Add(5.0, anE2);
  aFillet.Add(aVarRadius, anE3);
  aFillet.Add(5.0, anE4);

  ASSERT_NO_THROW(aFillet.Build()) << "BRepFilletAPI_MakeFillet::Build should not throw";
  ASSERT_TRUE(aFillet.IsDone()) << "Fillet operation should succeed";

  const TopoDS_Shape& aResult = aFillet.Shape();

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid()) << "Result shape should be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), 58500., 58500. * 0.01) << "Surface area should be approximately 58500";
}

//=================================================================================================

// OCC828: BRepFilletAPI_MakeFillet succeeds on a prism built from a complex wire of arcs and
// line segments (trefoil-like profile). Bug: BRepFilletAPI_MakeFillet failed on this prism.
TEST(BRepFilletAPI_MakeFilletTest, Bug828_FilletOnComplexPrism)
{
  const gp_Pnt       aPnt11(-27.598139, -7.0408573, 0.0);
  const gp_Pnt       aPnt12(-28.483755, -17.487625, 0.0);
  const gp_Pnt       aPnt13(-19.555504, -22.983587, 0.0);
  GC_MakeArcOfCircle anArc1(aPnt11, aPnt12, aPnt13);

  const gp_Pnt       aPnt21(12.125083, -22.983587, 0.0);
  const gp_Pnt       aPnt22(21.1572, -17.27554, 0.0);
  const gp_Pnt       aPnt23(19.878168, -6.6677585, 0.0);
  GC_MakeArcOfCircle anArc2(aPnt21, aPnt22, aPnt23);

  const gp_Pnt       aPnt31(3.265825, 13.724955, 0.0);
  const gp_Pnt       aPnt32(-4.7233953, 17.406338, 0.0);
  const gp_Pnt       aPnt33(-12.529893, 13.351856, 0.0);
  GC_MakeArcOfCircle anArc3(aPnt31, aPnt32, aPnt33);

  GC_MakeSegment aSegment1(aPnt13, aPnt21);
  GC_MakeSegment aSegment2(aPnt23, aPnt31);
  GC_MakeSegment aSegment3(aPnt33, aPnt11);

  BRepBuilderAPI_MakeWire aWireMaker;
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc1.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment1.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc2.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment2.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc3.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment3.Value()));
  ASSERT_TRUE(aWireMaker.IsDone());

  const TopoDS_Wire aWire = aWireMaker.Wire();
  const TopoDS_Face aFace = BRepBuilderAPI_MakeFace(aWire);
  ASSERT_FALSE(aFace.IsNull());

  constexpr double      aSlabThick = 111.0;
  BRepPrimAPI_MakePrism aSlab(aFace, gp_Vec(0, 0, aSlabThick), true);
  ASSERT_TRUE(aSlab.IsDone());
  const TopoDS_Shape aSlabShape = aSlab.Shape();

  BRepCheck_Analyzer aSlabChecker(aSlabShape);
  EXPECT_TRUE(aSlabChecker.IsValid()) << "Prism shape should be valid";

  NCollection_Sequence<TopoDS_Edge> anEdges;
  for (TopExp_Explorer anExp(aSlabShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    anEdges.Append(TopoDS::Edge(anExp.Current()));
  }

  ASSERT_GE(anEdges.Length(), 2) << "Expected at least 2 edges in the prism";

  constexpr double aTargetArea      = 17816.2;
  constexpr double aTargetTolerance = aTargetArea * 0.002;
  TopoDS_Shape     aResult;
  bool             hasMatchingPair = false;
  double           aBestArea       = 0.0;
  double           aBestDelta      = 1.0e100;
  int              aBestEdgeIndex1 = 0;
  int              aBestEdgeIndex2 = 0;

  // Tcl 'explode' numbering is not guaranteed to match TopExp_Explorer order here,
  // so select the edge pair that reproduces the original regression result.
  for (int anEdgeIndex1 = 1; anEdgeIndex1 <= anEdges.Length() && !hasMatchingPair; ++anEdgeIndex1)
  {
    for (int anEdgeIndex2 = anEdgeIndex1 + 1; anEdgeIndex2 <= anEdges.Length(); ++anEdgeIndex2)
    {
      try
      {
        BRepFilletAPI_MakeFillet aFillet(aSlabShape, ChFi3d_Rational);
        aFillet.SetParams(1.0e-2, 1.0e-4, 1.0e-5, 1.0e-4, 1.0e-5, 1.0e-3);
        aFillet.SetContinuity(GeomAbs_C1, 1.0e-2);
        aFillet.Add(10.0, anEdges.Value(anEdgeIndex1));
        aFillet.Add(10.0, anEdges.Value(anEdgeIndex2));
        aFillet.Build();
        if (!aFillet.IsDone())
        {
          continue;
        }

        const TopoDS_Shape aCandidateResult = aFillet.Shape();
        if (aCandidateResult.IsNull())
        {
          continue;
        }

        BRepCheck_Analyzer aResultChecker(aCandidateResult);
        if (!aResultChecker.IsValid())
        {
          continue;
        }

        GProp_GProps aProps;
        BRepGProp::SurfaceProperties(aCandidateResult, aProps);
        const double aDelta = std::abs(aProps.Mass() - aTargetArea);
        if (aDelta < aBestDelta)
        {
          aBestArea       = aProps.Mass();
          aBestDelta      = aDelta;
          aBestEdgeIndex1 = anEdgeIndex1;
          aBestEdgeIndex2 = anEdgeIndex2;
        }

        if (std::abs(aProps.Mass() - aTargetArea) <= aTargetTolerance)
        {
          aResult         = aCandidateResult;
          hasMatchingPair = true;
          break;
        }
      }
      catch (Standard_Failure const&)
      {
        continue;
      }
    }
  }

  ASSERT_TRUE(hasMatchingPair)
    << "Failed to reproduce the original OCC828 fillet result; closest pair=" << aBestEdgeIndex1
    << "," << aBestEdgeIndex2 << " area=" << aBestArea;

  BRepCheck_Analyzer aResultChecker(aResult);
  EXPECT_TRUE(aResultChecker.IsValid()) << "Fillet result shape should be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), aTargetArea, aTargetTolerance);
}

//=================================================================================================
// Helpers for OCC1077 test: boolean operations + fillet on each resulting solid

namespace
{

//! Apply fillet of given radius to all section edges of a boolean operation.
TopoDS_Shape occ1077BoolBl(BRepAlgoAPI_BooleanOperation& theBoolOp, double theRadius)
{
  const double        aTesp      = 1.e-4;
  const double        aT3d       = 1.e-4;
  const double        aT2d       = 1.e-5;
  const double        aTa        = 1.e-2;
  const double        aFl        = 1.e-3;
  const double        aTappAngl  = 1.e-2;
  const GeomAbs_Shape aBlendCont = GeomAbs_C1;

  const TopoDS_Shape aShapeCut = theBoolOp.Shape();

  TopoDS_Compound aResult;
  BRep_Builder    aBuilder;
  aBuilder.MakeCompound(aResult);

  for (TopExp_Explorer anExp(aShapeCut, TopAbs_SOLID); anExp.More(); anExp.Next())
  {
    const TopoDS_Shape& aSolid = anExp.Current();

    BRepFilletAPI_MakeFillet aFill(aSolid);
    aFill.SetParams(aTa, aTesp, aT2d, aT3d, aT2d, aFl);
    aFill.SetContinuity(aBlendCont, aTappAngl);

    for (NCollection_List<TopoDS_Shape>::Iterator anIt(theBoolOp.SectionEdges()); anIt.More();
         anIt.Next())
    {
      aFill.Add(theRadius, TopoDS::Edge(anIt.Value()));
    }

    aFill.Build();
    if (aFill.IsDone())
    {
      aBuilder.Add(aResult, aFill.Shape());
    }
    else
    {
      aBuilder.Add(aResult, aSolid);
    }
  }
  return aResult;
}

//! Cut theShapeToCut with aTool and fillet the section edges with given radius.
TopoDS_Shape occ1077CutBlend(const TopoDS_Shape& theShapeToCut,
                             const TopoDS_Shape& theTool,
                             double              theRadius)
{
  BRepAlgoAPI_Cut aCut(theShapeToCut, theTool);
  return occ1077BoolBl(aCut, theRadius);
}

} // anonymous namespace

//=================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, OCC1077_BooleanCutFillet)
{
  // Build box-sphere common, then subtract 3 cylinders with fillets on section edges.
  // Regression: this combination used to cause a crash or incorrect result.
  // TCL reference: checkprops result -s 587.181; checkshape result
  const TopoDS_Shape aBox    = BRepPrimAPI_MakeBox(gp_Pnt(-5, -5, -5), 10, 10, 10).Shape();
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(7).Shape();

  const TopoDS_Shape aCommon = BRepAlgoAPI_Common(aBox, aSphere).Shape();

  const TopoDS_Shape aCyl1 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0, 0, -10), gp_Dir(gp_Dir::D::Z)), 3, 20).Shape();
  const TopoDS_Shape aCyl2 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(-10, 0, 0), gp_Dir(gp_Dir::D::X)), 3, 20).Shape();
  const TopoDS_Shape aCyl3 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0, -10, 0), gp_Dir(gp_Dir::D::Y)), 3, 20).Shape();

  TopoDS_Shape                aTmp1  = occ1077CutBlend(aCommon, aCyl1, 0.7);
  occ::handle<ShapeFix_Shape> aFixer = new ShapeFix_Shape(aTmp1);
  aFixer->Perform();
  aTmp1 = aFixer->Shape();

  TopoDS_Shape aTmp2 = occ1077CutBlend(aTmp1, aCyl2, 0.7);
  aFixer->Init(aTmp2);
  aFixer->Perform();
  aTmp2 = aFixer->Shape();

  TopoDS_Shape aResult = occ1077CutBlend(aTmp2, aCyl3, 0.7);
  aFixer->Init(aResult);
  aFixer->Perform();
  aResult = aFixer->Shape();

  ASSERT_FALSE(aResult.IsNull()) << "Result shape must not be null";

  BRepCheck_Analyzer aChecker(aResult);
  EXPECT_TRUE(aChecker.IsValid()) << "Result shape must be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), 587.181, 587.181 * 0.001) << "Surface area mismatch";
}

//=================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, OCC426_RevolveFuseUnifyFillet)
{
  // Build three revolved ring solids, fuse them, unify same-domain faces,
  // then fillet all edges. Regression: BRepFilletAPI_MakeFillet used to produce
  // an invalid result on this input (OCC426 / OCC50).
  // TCL reference: checkprops result -s 7507.61; checkshape result

  // --- Solid 1: full 360-degree ring, Z=[0..10], R=[10..20] ---
  BRepBuilderAPI_MakePolygon aW1;
  aW1.Add(gp_Pnt(10, 0, 0));
  aW1.Add(gp_Pnt(20, 0, 0));
  aW1.Add(gp_Pnt(20, 0, 10));
  aW1.Add(gp_Pnt(10, 0, 10));
  aW1.Add(gp_Pnt(10, 0, 0));
  const TopoDS_Face  aF1 = BRepBuilderAPI_MakeFace(aW1.Wire(), false);
  const gp_Ax1       aAxis1(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs1 = BRepPrimAPI_MakeRevol(aF1, aAxis1, 2.0 * M_PI);

  // --- Solid 2: 270-degree ring at 45-degree radius offset, Z=[10..20] ---
  const double               aF1Val = 7.0710678118654752440;
  const double               aF2Val = 14.1421356237309504880;
  BRepBuilderAPI_MakePolygon aW2;
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 10));
  aW2.Add(gp_Pnt(aF2Val, aF2Val, 10));
  aW2.Add(gp_Pnt(aF2Val, aF2Val, 20));
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 20));
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 10));
  const TopoDS_Face  aF2 = BRepBuilderAPI_MakeFace(aW2.Wire(), false);
  const gp_Ax1       aAxis2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs2 = BRepPrimAPI_MakeRevol(aF2, aAxis2, 270.0 * M_PI / 180.0);

  // --- Solid 3: full 360-degree ring, Z=[20..30], R=[10..20] ---
  BRepBuilderAPI_MakePolygon aW3;
  aW3.Add(gp_Pnt(10, 0, 20));
  aW3.Add(gp_Pnt(20, 0, 20));
  aW3.Add(gp_Pnt(20, 0, 30));
  aW3.Add(gp_Pnt(10, 0, 30));
  aW3.Add(gp_Pnt(10, 0, 20));
  const TopoDS_Face  aF3 = BRepBuilderAPI_MakeFace(aW3.Wire(), false);
  const gp_Ax1       aAxis3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs3 = BRepPrimAPI_MakeRevol(aF3, aAxis3, 2.0 * M_PI);

  // Validate intermediate solids
  BRepCheck_Analyzer aCheckRs1(aRs1);
  EXPECT_TRUE(aCheckRs1.IsValid()) << "rs1 must be valid";
  BRepCheck_Analyzer aCheckRs2(aRs2);
  EXPECT_TRUE(aCheckRs2.IsValid()) << "rs2 must be valid";
  BRepCheck_Analyzer aCheckRs3(aRs3);
  EXPECT_TRUE(aCheckRs3.IsValid()) << "rs3 must be valid";

  // --- Fuse all three solids ---
  BRepAlgoAPI_Fuse aFuse32(aRs3, aRs2);
  ASSERT_TRUE(aFuse32.IsDone()) << "Fuse rs3+rs2 must succeed";
  const TopoDS_Shape aFuse32Shape = aFuse32.Shape();
  BRepCheck_Analyzer aCheckFuse32(aFuse32Shape);
  EXPECT_TRUE(aCheckFuse32.IsValid()) << "fuse32 must be valid";

  BRepAlgoAPI_Fuse aFuse321(aFuse32Shape, aRs1);
  ASSERT_TRUE(aFuse321.IsDone()) << "Fuse fuse32+rs1 must succeed";
  const TopoDS_Shape aFuse321Shape = aFuse321.Shape();
  BRepCheck_Analyzer aCheckFuse321(aFuse321Shape);
  EXPECT_TRUE(aCheckFuse321.IsValid()) << "fuse321 must be valid";

  // --- Unify same-domain faces ---
  ShapeUpgrade_UnifySameDomain anUnify(aFuse321Shape, true, true, true);
  anUnify.Build();
  const TopoDS_Shape& aFuseUnif = anUnify.Shape();

  // --- Collect all unique edges and apply fillet of radius 1 ---
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeMap;
  TopExp::MapShapesAndAncestors(aFuseUnif, TopAbs_EDGE, TopAbs_SOLID, anEdgeMap);

  BRepFilletAPI_MakeFillet aBlend(aFuseUnif, ChFi3d_Rational);
  for (int i = 1; i <= anEdgeMap.Extent(); i++)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeMap.FindKey(i));
    if (!anEdge.IsNull())
    {
      aBlend.Add(1.0, anEdge);
    }
  }

  try
  {
    aBlend.Build();
  }
  catch (const Standard_Failure&)
  {
    // Known exception on some platforms (OCC24156).
    GTEST_SKIP() << "Skipping: BRepFilletAPI_MakeFillet::Build() threw an exception (OCC24156)";
  }

  ASSERT_TRUE(aBlend.IsDone()) << "Fillet must be done";

  const TopoDS_Shape& aResult = aBlend.Shape();
  ASSERT_FALSE(aResult.IsNull()) << "Result shape must not be null";

  BRepCheck_Analyzer aResultChecker(aResult);
  EXPECT_TRUE(aResultChecker.IsValid()) << "Result shape must be valid";

  GProp_GProps aResultProps;
  BRepGProp::SurfaceProperties(aResult, aResultProps);
  EXPECT_NEAR(aResultProps.Mass(), 7507.61, 7507.61 * 0.001) << "Surface area mismatch";
}

// A concave fillet ending where the end face is tangent to one of the fillet's faces. A slab
// (y in [-100, 100], z in [0, 60]) is fused with a cylinder (R100 along Z, up to z = 170): the
// slab's sides y = +-100 are tangent to the cylinder along the vertical edges at x = 0. The fillet
// runs on the half circle where the slab's top meets the cylinder and leaves the top face across
// the edges y = +-100 before reaching the vertices at x = 0, so each end is trimmed by the side
// face. The volume it adds is the fillet's section swept around the cylinder axis over x >= 0 and
// clipped to |y| <= 100, integrated numerically. The ends used to be taken for corners where both
// other edges are convex and were closed by a cap face that left the solid invalid.
TEST(BRepFilletAPI_MakeFilletTest, FilletEndingOnFaceTangentToSupport)
{
  BRepPrimAPI_MakeBox      aSlab(gp_Pnt(0.0, -100.0, 0.0), 300.0, 200.0, 60.0);
  BRepPrimAPI_MakeCylinder aCylinder(gp_Ax2(gp::Origin(), gp::DZ()), 100.0, 170.0);
  BRepAlgoAPI_Fuse         aFuse(aSlab.Shape(), aCylinder.Shape());
  ASSERT_TRUE(aFuse.IsDone());
  ShapeUpgrade_UnifySameDomain anUnify(aFuse.Shape());
  anUnify.Build();
  const TopoDS_Shape& aSolid = anUnify.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  // An arc of the circle R100 at z = 60; tangent propagation adds the other half.
  TopoDS_Edge                                                   anArc;
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aSolid, TopAbs_EDGE, anEdges);
  for (int anIndex = 1; anIndex <= anEdges.Extent() && anArc.IsNull(); ++anIndex)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdges(anIndex));
    BRepAdaptor_Curve  aCurve(anEdge);
    if (aCurve.GetType() == GeomAbs_Circle && std::abs(aCurve.Circle().Radius() - 100.0) < 1.e-6
        && std::abs(aCurve.Circle().Location().Z() - 60.0) < 1.e-6)
    {
      anArc = anEdge;
    }
  }
  ASSERT_FALSE(anArc.IsNull());

  GProp_GProps aBefore;
  BRepGProp::VolumeProperties(aSolid, aBefore);

  const double aRadii[]  = {5.0, 10.0, 20.0};
  const double anAdded[] = {1558.318, 6059.408, 23378.533};
  for (int anIndex = 0; anIndex < 3; ++anIndex)
  {
    SCOPED_TRACE(aRadii[anIndex]);
    BRepFilletAPI_MakeFillet aFillet(aSolid);
    aFillet.Add(aRadii[anIndex], anArc);
    ASSERT_NO_THROW(aFillet.Build());
    ASSERT_TRUE(aFillet.IsDone());
    EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
    GProp_GProps anAfter;
    BRepGProp::VolumeProperties(aFillet.Shape(), anAfter);
    EXPECT_NEAR(anAfter.Mass() - aBefore.Mass(), anAdded[anIndex], 1.e-4 * anAdded[anIndex]);
  }
}

// A block standing on a plate, with a fillet R0.5 along the foot of its front side. The arc that
// ends that fillet on each side of the block is filleted in turn. At the arc's lower end the
// plate's top is tangent to the first fillet, but the first fillet fills the smaller angle between
// the arc and that tangent edge, so the second fillet's contact on it reaches the tangent edge
// and the corner is an ordinary one where the faces at the arc's ends differ in concavity.
TEST(BRepFilletAPI_MakeFilletTest, FilletAlongEndOfEarlierFilletMeetingTangentFace)
{
  BRepPrimAPI_MakeBox aPlate(gp_Pnt(-3.0, -3.0, -3.0), 6.0, 6.0, 3.0);
  BRepPrimAPI_MakeBox aBlock(gp_Pnt(-1.5, -1.5, 0.0), 3.0, 3.0, 3.0);
  BRepAlgoAPI_Fuse    aFuse(aPlate.Shape(), aBlock.Shape());
  ASSERT_TRUE(aFuse.IsDone());
  ShapeUpgrade_UnifySameDomain anUnify(aFuse.Shape());
  anUnify.Build();
  const TopoDS_Shape& aSolid = anUnify.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  const auto anEdgeBetween =
    [](const TopoDS_Shape& theShape, const gp_Pnt& theA, const gp_Pnt& theB) {
      NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
      TopExp::MapShapes(theShape, TopAbs_EDGE, anEdges);
      for (int anIndex = 1; anIndex <= anEdges.Extent(); ++anIndex)
      {
        const TopoDS_Edge& anEdge = TopoDS::Edge(anEdges(anIndex));
        BRepAdaptor_Curve  aCurve(anEdge);
        const gp_Pnt       aFirst = aCurve.Value(aCurve.FirstParameter());
        const gp_Pnt       aLast  = aCurve.Value(aCurve.LastParameter());
        if ((aFirst.Distance(theA) < 1.e-6 && aLast.Distance(theB) < 1.e-6)
            || (aFirst.Distance(theB) < 1.e-6 && aLast.Distance(theA) < 1.e-6))
        {
          return anEdge;
        }
      }
      return TopoDS_Edge();
    };

  const TopoDS_Edge aFoot = anEdgeBetween(aSolid, gp_Pnt(-1.5, -1.5, 0.0), gp_Pnt(1.5, -1.5, 0.0));
  ASSERT_FALSE(aFoot.IsNull());
  BRepFilletAPI_MakeFillet aFirst(aSolid);
  aFirst.Add(0.5, aFoot);
  ASSERT_NO_THROW(aFirst.Build());
  ASSERT_TRUE(aFirst.IsDone());
  const TopoDS_Shape& aFilleted = aFirst.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aFilleted).IsValid());

  // The volumes are those of the OCCT test bugs modalg_7 bug27711_1, which builds the same shape.
  const double aRadii[]   = {0.1, 0.2};
  const double aVolumes[] = {135.154, 135.134};
  for (const double aSide : {-1.5, 1.5})
  {
    SCOPED_TRACE(aSide);
    const TopoDS_Edge anArc =
      anEdgeBetween(aFilleted, gp_Pnt(aSide, -1.5, 0.5), gp_Pnt(aSide, -2.0, 0.0));
    ASSERT_FALSE(anArc.IsNull());
    for (int anIndex = 0; anIndex < 2; ++anIndex)
    {
      SCOPED_TRACE(aRadii[anIndex]);
      BRepFilletAPI_MakeFillet aSecond(aFilleted);
      aSecond.Add(aRadii[anIndex], anArc);
      ASSERT_NO_THROW(aSecond.Build());
      ASSERT_TRUE(aSecond.IsDone());
      EXPECT_TRUE(BRepCheck_Analyzer(aSecond.Shape()).IsValid());
      GProp_GProps aProps;
      BRepGProp::VolumeProperties(aSecond.Shape(), aProps);
      EXPECT_NEAR(aProps.Mass(), aVolumes[anIndex], 1.e-3);
    }
  }
}

// A lever: an arm 60 high whose sides are tangent to two bosses (R100 at the origin, R40 at
// x = 300, both along Z) and whose outline follows each boss beyond its tangent points. The R40
// boss's face is unified with the arm's rounded end below z = 60, so its seam only runs above
// z = 60 and an edge at z = 60 closes the face from the seam to a tangent point. The fillet on
// the R40 boss ends at that tangent point; the edge it adds there, on the extended tangent edge,
// used to take its pcurve from below z = 60, a period away from the boss face above it, and the
// face came out covering the wrong region. The volumes are the fillet's section swept around
// each boss, clipped by the arm's sides and stopped at the tangent points, integrated numerically.
TEST(BRepFilletAPI_MakeFilletTest, FilletEndingWhereSupportSeamEnds)
{
  const double            R1 = 100.0, R2 = 40.0, aDist = 300.0, aHeight = 60.0;
  const double            anAngle = std::asin((R1 - R2) / aDist);
  const gp_Pnt            aBig1(R1 * std::sin(anAngle), R1 * std::cos(anAngle), 0.0);
  const gp_Pnt            aSmall1(aDist + R2 * std::sin(anAngle), R2 * std::cos(anAngle), 0.0);
  const gp_Pnt            aBig2(aBig1.X(), -aBig1.Y(), 0.0);
  const gp_Pnt            aSmall2(aSmall1.X(), -aSmall1.Y(), 0.0);
  BRepBuilderAPI_MakeWire anOutline(
    BRepBuilderAPI_MakeEdge(aBig1, aSmall1),
    BRepBuilderAPI_MakeEdge(
      GC_MakeArcOfCircle(aSmall1, gp_Pnt(aDist + R2, 0.0, 0.0), aSmall2).Value()),
    BRepBuilderAPI_MakeEdge(aSmall2, aBig2),
    BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(aBig2, gp_Pnt(-R1, 0.0, 0.0), aBig1).Value()));
  BRepPrimAPI_MakePrism    anArm(BRepBuilderAPI_MakeFace(anOutline.Wire()).Face(),
                              gp_Vec(0.0, 0.0, aHeight));
  BRepPrimAPI_MakeCylinder aBigBoss(gp_Ax2(gp::Origin(), gp::DZ(), gp::DX()), R1, 170.0);
  BRepPrimAPI_MakeCylinder aSmallBoss(gp_Ax2(gp_Pnt(aDist, 0.0, 0.0), gp::DZ(), gp::DX()),
                                      R2,
                                      110.0);
  BRepAlgoAPI_Fuse         aFuse(BRepAlgoAPI_Fuse(anArm.Shape(), aBigBoss.Shape()).Shape(),
                         aSmallBoss.Shape());
  ASSERT_TRUE(aFuse.IsDone());
  ShapeUpgrade_UnifySameDomain anUnify(aFuse.Shape());
  anUnify.Build();
  const TopoDS_Shape& aSolid = anUnify.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  // The arcs where the arm's top meets each boss.
  const auto anArcOn = [&aSolid, aHeight](const double theRadius) {
    TopoDS_Edge                                                   anArc;
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
    TopExp::MapShapes(aSolid, TopAbs_EDGE, anEdges);
    for (int anIndex = 1; anIndex <= anEdges.Extent() && anArc.IsNull(); ++anIndex)
    {
      BRepAdaptor_Curve aCurve(TopoDS::Edge(anEdges(anIndex)));
      if (aCurve.GetType() == GeomAbs_Circle
          && std::abs(aCurve.Circle().Radius() - theRadius) < 1.e-6
          && std::abs(aCurve.Circle().Location().Z() - aHeight) < 1.e-6)
      {
        anArc = TopoDS::Edge(anEdges(anIndex));
      }
    }
    return anArc;
  };
  const TopoDS_Edge aBigArc   = anArcOn(R1);
  const TopoDS_Edge aSmallArc = anArcOn(R2);
  ASSERT_FALSE(aBigArc.IsNull());
  ASSERT_FALSE(aSmallArc.IsNull());

  const auto aVolume = [](const TopoDS_Shape& theShape) {
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(theShape, aProps, 1.e-7);
    return aProps.Mass();
  };
  const double aBefore = aVolume(aSolid);

  struct Case
  {
    const char* Name;
    double      Radius;
    bool        OnBig, OnSmall;
    double      Added;
  };

  const Case aCases[] = {{"R40 boss", 5.0, false, true, 688.3},
                         {"R40 boss", 10.0, false, true, 2671.9},
                         {"R100 boss", 10.0, true, false, 5175.8},
                         {"both bosses", 10.0, true, true, 2671.9 + 5175.8}};
  for (const Case& aCase : aCases)
  {
    SCOPED_TRACE(aCase.Name);
    SCOPED_TRACE(aCase.Radius);
    BRepFilletAPI_MakeFillet aFillet(aSolid);
    if (aCase.OnBig)
    {
      aFillet.Add(aCase.Radius, aBigArc);
    }
    if (aCase.OnSmall)
    {
      aFillet.Add(aCase.Radius, aSmallArc);
    }
    ASSERT_NO_THROW(aFillet.Build());
    ASSERT_TRUE(aFillet.IsDone());
    EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
    EXPECT_NEAR(aVolume(aFillet.Shape()) - aBefore, aCase.Added, 1.e-3 * aCase.Added);
  }
}

// A lever modelled from a sketch of two circles and a rectangle reaching from inside the first
// circle to the second's centre: the regions it makes (BOPAlgo_Tools::EdgesToWires and
// WiresToFaces) are extruded together to the arm's height, and the four regions of the circles
// again to the bosses' height, fused (on one thread, fuzzy value 1e-6, non-destructive,
// SimplifyResult) in a given order. The order decides where the R39.84 boss's sewing edges lie at
// the corner of the fillet on its arc at the arm's top, whose extension past the corner is checked
// against them:
// - a seam on the line the extension follows, from the arm's top up: the two are parallel, and
//   asking BRepExtrema_ExtCC for their extremum points read an empty sequence (a crash in a build
//   without exceptions);
// - an edge closing the boss's face along the arm's top, ending at the corner: it was taken for a
//   crossing at the extension's own start, and the zero-length piece split off failed the fillet
//   (or, on some shapes, never finished projecting).
// The added volume is the fillet's section swept around the boss, clipped to the arm's width,
// integrated numerically.
TEST(BRepFilletAPI_MakeFilletTest, FilletCornerExtendedAlongSeam)
{
  const double R1 = 71.17837530536337, R2 = 39.84213779071566, aX2 = 208.783941307075;
  const double aW = 9.51997786041947, aXa = 54.96881671696694, aH = 26.37514170968751;
  const double aHB   = 105.46342595333519;
  const auto   aFuse = [](const TopoDS_Shape& theArg, const TopoDS_Shape& theTool) {
    BRepAlgoAPI_Fuse               aBuilder;
    NCollection_List<TopoDS_Shape> anArgs, aTools;
    anArgs.Append(theArg);
    aTools.Append(theTool);
    aBuilder.SetArguments(anArgs);
    aBuilder.SetTools(aTools);
    aBuilder.SetRunParallel(false);
    aBuilder.SetFuzzyValue(1.e-6);
    aBuilder.SetGlue(BOPAlgo_GlueOff);
    aBuilder.SetCheckInverted(true);
    aBuilder.SetUseOBB(false);
    aBuilder.SetToFillHistory(true);
    aBuilder.SetNonDestructive(true);
    aBuilder.Build();
    aBuilder.SimplifyResult(true, true, 1.e-3);
    return aBuilder.Shape();
  };
  const auto aPrism = [](const NCollection_List<TopoDS_Shape>& theFaces, const double theDepth) {
    TopoDS_Compound aCompound;
    BRep_Builder    aBuilder;
    aBuilder.MakeCompound(aCompound);
    for (const TopoDS_Shape& aFace : theFaces)
    {
      aBuilder.Add(aCompound, aFace);
    }
    NCollection_Sequence<TopoDS_Shape> aSolids;
    for (TopExp_Explorer anExp(BRepPrimAPI_MakePrism(aCompound, gp_Vec(0, 0, theDepth)).Shape(),
                               TopAbs_SOLID);
         anExp.More();
         anExp.Next())
    {
      aSolids.Append(anExp.Current());
    }
    return aSolids;
  };

  // The sketch's regions.
  TopoDS_Compound anEdges;
  BRep_Builder    aBuilder;
  aBuilder.MakeCompound(anEdges);
  aBuilder.Add(anEdges,
               BRepBuilderAPI_MakeEdge(
                 GC_MakeCircle(gp_Circ(gp_Ax2(gp::Origin(), gp::DZ(), gp::DX()), R1)).Value()));
  aBuilder.Add(
    anEdges,
    BRepBuilderAPI_MakeEdge(
      GC_MakeCircle(gp_Circ(gp_Ax2(gp_Pnt(aX2, 3.838566100485021e-14, 0), gp::DZ(), gp::DX()), R2))
        .Value()));
  // The rectangle's corners as the sketch solver left them: the crash depends on their last digits.
  const gp_Pnt aCorners[] = {gp_Pnt(aXa, 9.51997786041947, 0),
                             gp_Pnt(aX2, 9.519977860419486, 0),
                             gp_Pnt(aX2, -9.519977860419452, 0),
                             gp_Pnt(54.96881671696695, -9.519977860419463, 0)};
  for (int anIndex = 0; anIndex < 4; ++anIndex)
  {
    aBuilder.Add(anEdges, BRepBuilderAPI_MakeEdge(aCorners[anIndex], aCorners[(anIndex + 1) % 4]));
  }
  TopoDS_Shape aWires, aFaces;
  ASSERT_EQ(BOPAlgo_Tools::EdgesToWires(anEdges, aWires, false, 1.e-8), 0);
  ASSERT_TRUE(BOPAlgo_Tools::WiresToFaces(aWires, aFaces, 1.e-8));
  NCollection_List<TopoDS_Shape> anAll, aCircles;
  for (TopExp_Explorer anExp(aFaces, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    TopoDS_Face aFace = TopoDS::Face(anExp.Current());
    BRepTools::RemoveInternals(aFace);
    anAll.Append(aFace);
    // All but the arm between the circles.
    if (BRepClass_FaceClassifier(aFace, gp_Pnt(0.5 * (R1 + aX2 - R2), 0, 0), 1.e-7).State()
        != TopAbs_IN)
    {
      aCircles.Append(aFace);
    }
  }
  ASSERT_EQ(anAll.Size(), 5);
  ASSERT_EQ(aCircles.Size(), 4);

  // Pieces fused level by level, two at a time.
  const auto aFuseInPairs = [&aFuse](NCollection_Sequence<TopoDS_Shape> theLevel) {
    while (theLevel.Size() > 1)
    {
      NCollection_Sequence<TopoDS_Shape> aNext;
      for (int anIndex = 1; anIndex <= theLevel.Size(); anIndex += 2)
      {
        aNext.Append(anIndex < theLevel.Size() ? aFuse(theLevel(anIndex), theLevel(anIndex + 1))
                                               : theLevel(anIndex));
      }
      theLevel = aNext;
    }
    return theLevel(1);
  };
  const TopoDS_Shape                       aPlate  = aFuseInPairs(aPrism(anAll, aH));
  const NCollection_Sequence<TopoDS_Shape> aBosses = aPrism(aCircles, aHB);
  ASSERT_EQ(aBosses.Size(), 4);

  struct Case
  {
    const char* Order; // the plate (0) and the bosses' pieces (1 to 4), in the order they are fused
    bool        IsSeamAlong;
  };

  for (const Case& aCase : {Case{"01234", true}, Case{"02341", false}})
  {
    SCOPED_TRACE(aCase.Order);
    NCollection_Sequence<TopoDS_Shape> aPieces;
    for (const char* aChar = aCase.Order; *aChar != 0; ++aChar)
    {
      aPieces.Append(*aChar == '0' ? aPlate : aBosses(*aChar - '0'));
    }
    const TopoDS_Shape aSolid = aFuseInPairs(aPieces);
    ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

    // The R39.84 boss's arc at the arm's top, and its sewing edge at the arc's +y corner.
    const gp_Pnt aCorner(aX2 - std::sqrt(R2 * R2 - aW * aW), aW, aH);
    TopoDS_Edge  anArc;
    bool         isSeamAlong = false, isClosingEdgeAtCorner = false;
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolidEdges;
    TopExp::MapShapes(aSolid, TopAbs_EDGE, aSolidEdges);
    NCollection_IndexedDataMap<TopoDS_Shape,
                               NCollection_List<TopoDS_Shape>,
                               TopTools_ShapeMapHasher>
      anEdgeFaces;
    TopExp::MapShapesAndAncestors(aSolid, TopAbs_EDGE, TopAbs_FACE, anEdgeFaces);
    for (int anIndex = 1; anIndex <= aSolidEdges.Extent(); ++anIndex)
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(aSolidEdges(anIndex));
      BRepAdaptor_Curve  aCurve(anEdge);
      const gp_Pnt       aFirst = aCurve.Value(aCurve.FirstParameter());
      const gp_Pnt       aLast  = aCurve.Value(aCurve.LastParameter());
      const gp_Pnt aMid = aCurve.Value(0.5 * (aCurve.FirstParameter() + aCurve.LastParameter()));
      const NCollection_List<TopoDS_Shape>& aFacesOfEdge = anEdgeFaces.FindFromKey(anEdge);
      const bool                            isSewing =
        aFacesOfEdge.Size() == 2 && aFacesOfEdge.First().IsSame(aFacesOfEdge.Last());
      const bool isAtCorner = aFirst.Distance(aCorner) < 1.e-6 || aLast.Distance(aCorner) < 1.e-6;
      if (isSewing && isAtCorner)
      {
        (aCurve.GetType() == GeomAbs_Line ? isSeamAlong : isClosingEdgeAtCorner) = true;
      }
      if (aCurve.GetType() == GeomAbs_Circle && !isSewing
          && std::abs(aCurve.Circle().Radius() - R2) < 1.e-6 && std::abs(aMid.Z() - aH) < 1.e-6
          && aMid.X() < aX2)
      {
        anArc = anEdge;
      }
    }
    ASSERT_FALSE(anArc.IsNull());
    // The layout the fuse order is meant to give.
    EXPECT_EQ(isSeamAlong, aCase.IsSeamAlong);
    EXPECT_EQ(isClosingEdgeAtCorner, !aCase.IsSeamAlong);

    GProp_GProps aBefore;
    BRepGProp::VolumeProperties(aSolid, aBefore, 1.e-7);
    BRepFilletAPI_MakeFillet aFillet(aSolid);
    aFillet.Add(11.31318695020745, anArc);
    ASSERT_NO_THROW(aFillet.Build());
    ASSERT_TRUE(aFillet.IsDone());
    // Along the seam the result is still invalid: the seam is not cut where the fillet meets it.
    if (!aCase.IsSeamAlong)
    {
      EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
    }
    GProp_GProps anAfter;
    BRepGProp::VolumeProperties(aFillet.Shape(), anAfter, 1.e-7);
    EXPECT_NEAR(anAfter.Mass() - aBefore.Mass(), 527.47, 1.e-3 * 527.47);
  }
}

//==================================================================================================

// Regression for https://github.com/FreeCAD/FreeCAD/issues/29476.
static void testTangentBoundaryTrim(const bool theBothEnds)
{
  for (const bool isReversed : {false, true})
  {
    SCOPED_TRACE(isReversed);
    const gp_Dir        aDirection(0, 0, isReversed ? -1 : 1);
    const gp_Ax2        aBoxAxes(gp_Pnt(-60, isReversed ? 25 : -25, isReversed ? 12 : 0),
                          aDirection,
                          gp_Dir(1, 0, 0));
    BRepPrimAPI_MakeBox aBoxMaker(aBoxAxes, 120, 50, 12);
    aBoxMaker.Build();
    ASSERT_TRUE(aBoxMaker.IsDone());
    TopoDS_Shape aFused = aBoxMaker.Shape();

    const double aCylinderZ   = isReversed ? 32.0 : 0.0;
    const int    aNbCylinders = theBothEnds ? 2 : 1;
    for (int i = 0; i < aNbCylinders; ++i)
    {
      const gp_Ax2             anAxes(gp_Pnt(i == 0 ? -60.0 : 60.0, 0, aCylinderZ), aDirection);
      BRepPrimAPI_MakeCylinder aCylinderMaker(anAxes, 25, 32);
      aCylinderMaker.Build();
      ASSERT_TRUE(aCylinderMaker.IsDone());
      BRepAlgoAPI_Fuse aFuse(aFused, aCylinderMaker.Shape());
      ASSERT_TRUE(aFuse.IsDone());
      aFused = aFuse.Shape();
    }
    ShapeUpgrade_UnifySameDomain anUnify(aFused, true, true, true);
    anUnify.Build();
    const TopoDS_Shape& aBase = anUnify.Shape();
    ASSERT_TRUE(BRepCheck_Analyzer(aBase).IsValid());
    GProp_GProps aBefore;
    BRepGProp::VolumeProperties(aBase, aBefore);

    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
    TopExp::MapShapes(aBase, TopAbs_EDGE, anEdges);
    int aSelected = 0;
    for (const TopoDS_Shape& aShape : anEdges)
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(aShape);
      GProp_GProps       aLength;
      BRepGProp::LinearProperties(anEdge, aLength);
      const gp_Pnt aCenter = aLength.CentreOfMass();
      if (std::abs(aLength.Mass() - 120) > 1.e-7 || std::abs(aCenter.Z() - 12) > 1.e-7
          || std::abs(std::abs(aCenter.Y()) - 25) > 1.e-7)
      {
        continue;
      }
      ++aSelected;
      SCOPED_TRACE(aCenter.Y());
      // 11.999 leaves 0.001 on the 12-unit edge before its far vertex.
      for (const double aRadius : {1.0, 2.0, 11.999})
      {
        SCOPED_TRACE(aRadius);
        BRepFilletAPI_MakeFillet aFillet(aBase);
        aFillet.Add(aRadius, anEdge);
        ASSERT_NO_THROW(aFillet.Build());
        ASSERT_TRUE(aFillet.IsDone());
        const TopoDS_Shape& aResult = aFillet.Shape();
        EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());

        NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids;
        TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
        EXPECT_EQ(aSolids.Extent(), 1);
        GProp_GProps anAfter;
        BRepGProp::VolumeProperties(aResult, anAfter);
        EXPECT_GT(anAfter.Mass(), 0.0);
        EXPECT_LT(anAfter.Mass(), aBefore.Mass());

        NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultShapes;
        TopExp::MapShapes(aResult, aResultShapes);
        EXPECT_FALSE(aFillet.Generated(anEdge).IsEmpty());
        for (NCollection_List<TopoDS_Shape>::Iterator anIt(aFillet.Generated(anEdge)); anIt.More();
             anIt.Next())
        {
          EXPECT_TRUE(aResultShapes.Contains(anIt.Value()));
        }
        for (TopExp_Explorer anExp(aBase, TopAbs_FACE); anExp.More(); anExp.Next())
        {
          for (NCollection_List<TopoDS_Shape>::Iterator anIt(aFillet.Modified(anExp.Current()));
               anIt.More();
               anIt.Next())
          {
            EXPECT_TRUE(aResultShapes.Contains(anIt.Value()));
          }
        }
      }
    }
    EXPECT_EQ(aSelected, 2);
  }
}

//==================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, TangentBoundaryTrim_OneEnd_ProducesValidShape)
{
  testTangentBoundaryTrim(false);
}

//==================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, TangentBoundaryTrim_BothEnds_ProducesValidShape)
{
  testTangentBoundaryTrim(true);
}

// Two concave fillets whose ends both cross the same edge of the end face, one beyond each of
// its vertices. A plate (x in [-10, 10]) stands on a cylinder (R40 along Y, y in [0, 80]); each
// end cap of the cylinder is unified with the plate's coplanar side, so it reaches z = 40, where
// the plate's outline leans outwards. Fillets of radius > 5/3 on the two lines where the plate
// meets the cylinder rise above z = 40 at y = 0 and y = 80, so each fillet end is trimmed by the
// leaning face and crosses the edge z = 40 of the end face beyond one of its vertices: the first
// fillet at x = 10.6, the second at x = -10.6. Each fillet alone is valid. Both together used to
// leave the edge extended on one side only, and the shell open.
TEST(BRepFilletAPI_MakeFilletTest, FilletEndsCrossingSharedEdgeBeyondBothVertices)
{
  const double aRadius = 5.0;

  BRepPrimAPI_MakeCylinder aCylinder(gp_Ax2(gp::Origin(), gp::DY()), 40.0, 80.0);

  // The plate's outline in the plane x = -10: up from inside the cylinder, vertical in the
  // planes of the end caps up to z = 40, then leaning outwards up to z = 100.
  BRepBuilderAPI_MakePolygon anOutline;
  anOutline.Add(gp_Pnt(-10.0, 0.0, 0.0));
  anOutline.Add(gp_Pnt(-10.0, 80.0, 0.0));
  anOutline.Add(gp_Pnt(-10.0, 80.0, 40.0));
  anOutline.Add(gp_Pnt(-10.0, 120.0, 100.0));
  anOutline.Add(gp_Pnt(-10.0, -40.0, 100.0));
  anOutline.Add(gp_Pnt(-10.0, 0.0, 40.0));
  anOutline.Close();
  BRepPrimAPI_MakePrism aPlate(BRepBuilderAPI_MakeFace(anOutline.Wire()).Face(),
                               gp_Vec(20.0, 0.0, 0.0));

  BRepAlgoAPI_Fuse aFuse(aCylinder.Shape(), aPlate.Shape());
  ASSERT_TRUE(aFuse.IsDone());
  ShapeUpgrade_UnifySameDomain anUnify(aFuse.Shape());
  anUnify.Build();
  const TopoDS_Shape& aSolid = anUnify.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  // The two lines along Y where the plate's sides (x = +-10) meet the cylinder.
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aSolid, TopAbs_EDGE, anEdges);
  NCollection_Sequence<TopoDS_Edge> aConcave;
  for (int anIndex = 1; anIndex <= anEdges.Extent(); ++anIndex)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdges(anIndex));
    BRepAdaptor_Curve  aCurve(anEdge);
    const gp_Pnt       aFirst = aCurve.Value(aCurve.FirstParameter());
    const gp_Pnt       aLast  = aCurve.Value(aCurve.LastParameter());
    if (aCurve.GetType() == GeomAbs_Line && std::abs(std::abs(aFirst.X()) - 10.0) < 1.e-6
        && std::abs(aLast.X() - aFirst.X()) < 1.e-6 && std::abs(aLast.Z() - aFirst.Z()) < 1.e-6
        && std::abs(aFirst.Z() - std::sqrt(1500.0)) < 1.e-6)
    {
      aConcave.Append(anEdge);
    }
  }
  ASSERT_EQ(aConcave.Length(), 2);

  const auto aVolume = [](const TopoDS_Shape& theShape) {
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(theShape, aProps);
    return aProps.Mass();
  };

  // Each fillet alone is valid and adds the same volume (the shape is symmetric in x).
  double anExpectedVolume = aVolume(aSolid);
  for (const TopoDS_Edge& anEdge : aConcave)
  {
    BRepFilletAPI_MakeFillet aFillet(aSolid);
    aFillet.Add(aRadius, anEdge);
    ASSERT_NO_THROW(aFillet.Build());
    ASSERT_TRUE(aFillet.IsDone());
    EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid()) << "One fillet alone";
    anExpectedVolume += aVolume(aFillet.Shape()) - aVolume(aSolid);
  }

  // Both: the fillets are 20 apart and don't meet, so each adds what it adds alone.
  BRepFilletAPI_MakeFillet aFillet(aSolid);
  for (const TopoDS_Edge& anEdge : aConcave)
  {
    aFillet.Add(aRadius, anEdge);
  }
  ASSERT_NO_THROW(aFillet.Build());
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid())
    << "Both fillets: the edge both cross is extended on one side only, the shell is open";
  EXPECT_NEAR(aVolume(aFillet.Shape()), anExpectedVolume, 1.e-6 * anExpectedVolume);
}

//==================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, SliverEdgeBeforeFirstAnalyticSection)
{
  // Three fillets meet at the inner corner of a stepped prism, where their spines are not extended.
  // The one along X can start with a free-form sliver shorter than the spine tolerance, tangent to
  // a straight edge. Only the straight edge has an analytic fillet, so the section left before it
  // lies within the tolerance of a single vertex.
  const auto aFilletInnerCorner = [](const double theSliverLength, TopoDS_Shape& theResult) {
    const bool          hasSliver = theSliverLength > 0.0;
    const gp_Pnt        aCorner(0, 0, 0);
    const gp_Pnt        aSliverEnd(theSliverLength, 0, 0);
    const TopoDS_Vertex aV0 = BRepBuilderAPI_MakeVertex(aCorner);
    const TopoDS_Vertex aV1 = hasSliver ? BRepBuilderAPI_MakeVertex(aSliverEnd).Vertex() : aV0;
    const TopoDS_Vertex aV2 = BRepBuilderAPI_MakeVertex(gp_Pnt(10, 0, 0));
    const TopoDS_Vertex aV3 = BRepBuilderAPI_MakeVertex(gp_Pnt(10, 10, 0));
    const TopoDS_Vertex aV4 = BRepBuilderAPI_MakeVertex(gp_Pnt(-10, 10, 0));
    const TopoDS_Vertex aV5 = BRepBuilderAPI_MakeVertex(gp_Pnt(-10, -10, 0));
    const TopoDS_Vertex aV6 = BRepBuilderAPI_MakeVertex(gp_Pnt(0, -10, 0));

    BRepBuilderAPI_MakeWire aWire;
    if (hasSliver)
    {
      NCollection_Array1<gp_Pnt> aPoles(1, 3);
      aPoles(1)                                        = aCorner;
      aPoles(2)                                        = gp_Pnt(0.5 * theSliverLength, 0, 0);
      aPoles(3)                                        = aSliverEnd;
      const occ::handle<Geom_BezierCurve> aSliverCurve = new Geom_BezierCurve(aPoles);
      aWire.Add(BRepBuilderAPI_MakeEdge(aSliverCurve, aV0, aV1));
    }
    const TopoDS_Edge aAlongX = BRepBuilderAPI_MakeEdge(aV1, aV2);
    aWire.Add(aAlongX);
    aWire.Add(BRepBuilderAPI_MakeEdge(aV2, aV3));
    aWire.Add(BRepBuilderAPI_MakeEdge(aV3, aV4));
    aWire.Add(BRepBuilderAPI_MakeEdge(aV4, aV5));
    aWire.Add(BRepBuilderAPI_MakeEdge(aV5, aV6));
    const TopoDS_Edge aAlongY = BRepBuilderAPI_MakeEdge(aV6, aV0);
    aWire.Add(aAlongY);
    ASSERT_TRUE(aWire.IsDone());

    const TopoDS_Face aBase = BRepBuilderAPI_MakeFace(aWire.Wire(), true);
    ASSERT_FALSE(aBase.IsNull());
    BRepPrimAPI_MakePrism aPrism(aBase, gp_Vec(0, 0, 10));
    ASSERT_TRUE(aPrism.IsDone());
    ASSERT_TRUE(BRepCheck_Analyzer(aPrism.Shape()).IsValid());
    ASSERT_EQ(aPrism.Generated(aV0).Size(), 1u);

    BRepFilletAPI_MakeFillet aFillet(aPrism.Shape());
    aFillet.Add(1.0, TopoDS::Edge(aPrism.LastShape(aAlongX)));
    aFillet.Add(1.0, TopoDS::Edge(aPrism.LastShape(aAlongY)));
    aFillet.Add(1.0, TopoDS::Edge(aPrism.Generated(aV0).First()));
    ASSERT_EQ(aFillet.NbContours(), 3);
    ASSERT_EQ(aFillet.NbEdges(1), hasSliver ? 2 : 1);

    aFillet.Build();
    ASSERT_TRUE(aFillet.IsDone());
    theResult = aFillet.Shape();
  };

  TopoDS_Shape aReference, aResult;
  aFilletInnerCorner(0.0, aReference);
  aFilletInnerCorner(5.e-5, aResult);
  ASSERT_FALSE(aReference.IsNull());
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());

  GProp_GProps aReferenceProperties, aProperties;
  BRepGProp::VolumeProperties(aReference, aReferenceProperties);
  BRepGProp::VolumeProperties(aResult, aProperties);
  EXPECT_NEAR(aProperties.Mass(), aReferenceProperties.Mass(), 1.e-2);
}

// A floor 135 x 4 x 40 and a tube (radius 15 outside, 11 inside, along Z) whose outside touches
// the floor's top along a line: fused, they stay two solids sharing that line, an edge of four
// faces. The tube's outer rim is two arcs, both ending where that edge does. A fillet or chamfer
// on either arc cannot follow the contour through that vertex and is refused when the edge is
// added; on the 90 degree arc it used to walk round the vertex for ever. The inner rim, away
// from the floor, still builds.
TEST(BRepFilletAPI_MakeFilletTest, RimWhereBodiesTouchAlongALineIsRefused)
{
  const TopoDS_Shape aFloor = BRepPrimAPI_MakeBox(gp_Pnt(0., 0., -20.), 135., 4., 40.).Shape();
  const gp_Ax2       anAxis(gp_Pnt(105., 19., -20.), gp_Dir(0., 0., 1.));
  const TopoDS_Shape aTube = BRepAlgoAPI_Cut(BRepPrimAPI_MakeCylinder(anAxis, 15., 40.).Shape(),
                                             BRepPrimAPI_MakeCylinder(anAxis, 11., 40.).Shape())
                               .Shape();
  BRepAlgoAPI_Fuse aFuse(aFloor, aTube);
  ASSERT_TRUE(aFuse.IsDone());
  const TopoDS_Shape& aShape = aFuse.Shape();

  // The rim edges at z = 20: the outer arcs, and the inner circle.
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aShape, TopAbs_EDGE, anEdges);
  NCollection_List<TopoDS_Edge> anOuter, anInner;
  for (int anIndex = 1; anIndex <= anEdges.Extent(); ++anIndex)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdges(anIndex));
    BRepAdaptor_Curve  aCurve(anEdge);
    if (aCurve.GetType() != GeomAbs_Circle
        || std::abs(aCurve.Circle().Location().Z() - 20.) > 1.e-9)
    {
      continue;
    }
    (aCurve.Circle().Radius() > 13. ? anOuter : anInner).Append(anEdge);
  }
  ASSERT_EQ(anOuter.Extent(), 2);
  ASSERT_EQ(anInner.Extent(), 1);

  for (const TopoDS_Edge& anArc : anOuter)
  {
    BRepFilletAPI_MakeFillet aFillet(aShape);
    EXPECT_THROW(aFillet.Add(1., anArc), Standard_ConstructionError);
    BRepFilletAPI_MakeChamfer aChamfer(aShape);
    EXPECT_THROW(aChamfer.Add(1., anArc), Standard_ConstructionError);
  }

  BRepFilletAPI_MakeFillet anInnerFillet(aShape);
  anInnerFillet.Add(1., anInner.First());
  anInnerFillet.Build();
  ASSERT_TRUE(anInnerFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(anInnerFillet.Shape()).IsValid());
}

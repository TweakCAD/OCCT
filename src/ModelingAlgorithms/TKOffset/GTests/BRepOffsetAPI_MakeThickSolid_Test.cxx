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

#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffset_Analyse.hxx>
#include <BRepOffset_Interval.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <GProp_GProps.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_List.hxx>
#include <Precision.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>

#include <cmath>

#include <gtest/gtest.h>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <gp_Vec.hxx>

TEST(BRepOffsetAPI_MakeThickSolidTest, HollowBox)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  // Get the first face to remove.
  TopExp_Explorer anExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(anExp.More());
  TopoDS_Face aFaceToRemove = TopoDS::Face(anExp.Current());

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  aFacesToRemove.Append(aFaceToRemove);

  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidByJoin(aBox, aFacesToRemove, -1.0, Precision::Confusion());
  aMaker.Build();

  ASSERT_TRUE(aMaker.IsDone());

  const TopoDS_Shape& aResult = aMaker.Shape();
  EXPECT_FALSE(aResult.IsNull());

  BRepCheck_Analyzer aChecker(aResult);
  EXPECT_TRUE(aChecker.IsValid());
}

TEST(BRepOffsetAPI_MakeThickSolidTest, HollowBoxVolume)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  GProp_GProps aOrigProps;
  BRepGProp::VolumeProperties(aBox, aOrigProps);
  const double anOrigVolume = aOrigProps.Mass();

  TopExp_Explorer anExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(anExp.More());
  TopoDS_Face aFaceToRemove = TopoDS::Face(anExp.Current());

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  aFacesToRemove.Append(aFaceToRemove);

  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidByJoin(aBox, aFacesToRemove, -1.0, Precision::Confusion());
  aMaker.Build();

  ASSERT_TRUE(aMaker.IsDone());

  const TopoDS_Shape& aResult = aMaker.Shape();
  ASSERT_FALSE(aResult.IsNull());

  GProp_GProps aHollowProps;
  BRepGProp::VolumeProperties(aResult, aHollowProps);
  const double aHollowVolume = aHollowProps.Mass();

  // Hollowed box must have less volume than the original solid.
  EXPECT_LT(aHollowVolume, anOrigVolume);
}

TEST(BRepOffsetAPI_MakeThickSolidTest, MakeThickSolidBySimple)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  // Extract a single face (non-closed shell) for MakeThickSolidBySimple.
  TopExp_Explorer anExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(anExp.More());
  TopoDS_Face aFace = TopoDS::Face(anExp.Current());

  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidBySimple(aFace, 2.0);
  aMaker.Build();

  ASSERT_TRUE(aMaker.IsDone());

  const TopoDS_Shape& aResult = aMaker.Shape();
  EXPECT_FALSE(aResult.IsNull());

  BRepCheck_Analyzer aChecker(aResult);
  EXPECT_TRUE(aChecker.IsValid());
}

TEST(BRepOffsetAPI_MakeThickSolidTest, ThickSolidLargerVolume)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  // Extract a single face for MakeThickSolidBySimple.
  TopExp_Explorer anExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(anExp.More());
  TopoDS_Face aFace = TopoDS::Face(anExp.Current());

  // Compute the area of the original face to estimate expected volume.
  GProp_GProps aFaceProps;
  BRepGProp::SurfaceProperties(aFace, aFaceProps);
  const double aFaceArea = aFaceProps.Mass();

  const double                 anOffset = 2.0;
  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidBySimple(aFace, anOffset);
  aMaker.Build();

  ASSERT_TRUE(aMaker.IsDone());

  const TopoDS_Shape& aResult = aMaker.Shape();
  ASSERT_FALSE(aResult.IsNull());

  GProp_GProps aResultProps;
  BRepGProp::VolumeProperties(aResult, aResultProps);
  const double aResultVolume = std::abs(aResultProps.Mass());

  // The thickened face should produce a solid with volume > 0.
  // A planar face of area A thickened by offset d produces volume approximately A*d.
  EXPECT_GT(aResultVolume, aFaceArea * anOffset * 0.5);
}

// A bottle revolved about the Y axis: a cylinder wall of radius 35, a quadratic spline shoulder
// that leaves the wall at about 4.2 degrees, and a neck of radius 14 that meets the shoulder at a
// concave corner. Hollowed 2 mm inward through the top face with sharp joins, the offset wall and
// the offset shoulder must be intersected: at y = 19.9258 for radius 33, where taking the edge as
// tangent leaves the two offset faces about 0.15 mm apart.
TEST(BRepOffsetAPI_MakeThickSolidTest, NearlyTangentEdgeIsIntersected)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(35.0, 20.0, 0.0);
  aPoles(2) = gp_Pnt(32.7, 51.1, 0.0);
  aPoles(3) = gp_Pnt(14.0, 75.6, 0.0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;
  occ::handle<Geom_BSplineCurve> aShoulder = new Geom_BSplineCurve(aPoles, aKnots, aMults, 2);

  BRepBuilderAPI_MakeWire aWire;
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, -100.0, 0.0), gp_Pnt(35.0, -100.0, 0.0)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(35.0, -100.0, 0.0), aPoles(1)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aShoulder).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aPoles(3), gp_Pnt(14.0, 100.0, 0.0)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(14.0, 100.0, 0.0), gp_Pnt(0.0, 100.0, 0.0)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 100.0, 0.0), gp_Pnt(0.0, -100.0, 0.0)).Edge());
  ASSERT_TRUE(aWire.IsDone());
  const TopoDS_Face aProfile = BRepBuilderAPI_MakeFace(aWire.Wire()).Face();
  const TopoDS_Shape aBottle =
    BRepPrimAPI_MakeRevol(aProfile, gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)), 2.0 * M_PI)
      .Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aBottle).IsValid());

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  for (TopExp_Explorer anExp(aBottle, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    BRepAdaptor_Surface aSurf(TopoDS::Face(anExp.Current()));
    if (aSurf.GetType() == GeomAbs_Plane && std::abs(aSurf.Plane().Location().Y() - 100.0) < 1.e-7)
    {
      aFacesToRemove.Append(anExp.Current());
    }
  }
  ASSERT_EQ(aFacesToRemove.Extent(), 1);

  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidByJoin(aBottle,
                              aFacesToRemove,
                              -2.0,
                              1.e-3,
                              BRepOffset_Skin,
                              false,
                              false,
                              GeomAbs_Intersection);
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());
  const TopoDS_Shape& aResult = aMaker.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());

  // The inner vertex between the offset wall and the offset shoulder.
  int    aNbFound = 0;
  double aMaxTol  = 0.0;
  for (TopExp_Explorer anExp(aResult, TopAbs_VERTEX); anExp.More(); anExp.Next())
  {
    const TopoDS_Vertex& aV = TopoDS::Vertex(anExp.Current());
    const gp_Pnt         aP = BRep_Tool::Pnt(aV);
    if (std::abs(std::hypot(aP.X(), aP.Z()) - 33.0) < 1.e-3 && aP.Y() > 19.0 && aP.Y() < 21.0)
    {
      ++aNbFound;
      EXPECT_NEAR(aP.Y(), 19.9258, 1.e-4);
    }
  }
  EXPECT_GT(aNbFound, 0);
  for (TopExp_Explorer anExp(aResult, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aMaxTol = std::max(aMaxTol, BRep_Tool::Tolerance(TopoDS::Edge(anExp.Current())));
  }
  EXPECT_LT(aMaxTol, 1.e-3);

  // The wall volume by quadrature of the profiles is 81928.71; the offset shoulder runs on past the
  // spline's end to meet the neck, so the exact value depends a little on how it is extended.
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), 81928.71, 2.0);
}

// A cylinder of radius 10, open at its top, hollowed inward. A wall thinner than the radius
// builds; a thicker one would turn the offset of the cylindrical face inside out (a cylinder of
// radius t - 10 on the far side of the axis), which is refused with either join.
TEST(BRepOffsetAPI_MakeThickSolidTest, WallThickerThanRadiusIsRefused)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(10.0, 20.0).Shape();
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  for (TopExp_Explorer anExp(aCylinder, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    BRepAdaptor_Surface aSurf(TopoDS::Face(anExp.Current()));
    if (aSurf.GetType() == GeomAbs_Plane && aSurf.Plane().Location().Z() > 10.0)
    {
      aFacesToRemove.Append(anExp.Current());
    }
  }
  ASSERT_EQ(aFacesToRemove.Extent(), 1);

  for (const GeomAbs_JoinType aJoin : {GeomAbs_Arc, GeomAbs_Intersection})
  {
    for (const double aThickness : {2.0, 9.9})
    {
      BRepOffsetAPI_MakeThickSolid aMaker;
      aMaker.MakeThickSolidByJoin(aCylinder,
                                  aFacesToRemove,
                                  -aThickness,
                                  1.e-3,
                                  BRepOffset_Skin,
                                  false,
                                  false,
                                  aJoin);
      aMaker.Build();
      ASSERT_TRUE(aMaker.IsDone()) << aJoin << " " << aThickness;
      EXPECT_TRUE(BRepCheck_Analyzer(aMaker.Shape()).IsValid()) << aJoin << " " << aThickness;
      GProp_GProps aProps;
      BRepGProp::VolumeProperties(aMaker.Shape(), aProps);
      const double anInner = 10.0 - aThickness;
      EXPECT_NEAR(aProps.Mass(),
                  M_PI * (100.0 * 20.0 - anInner * anInner * (20.0 - aThickness)),
                  1.e-6)
        << aJoin << " " << aThickness;
    }

    for (const double aThickness : {10.01, 11.0, 15.0, 25.0})
    {
      BRepOffsetAPI_MakeThickSolid aMaker;
      aMaker.MakeThickSolidByJoin(aCylinder,
                                  aFacesToRemove,
                                  -aThickness,
                                  1.e-3,
                                  BRepOffset_Skin,
                                  false,
                                  false,
                                  aJoin);
      aMaker.Build();
      EXPECT_FALSE(aMaker.IsDone()) << aJoin << " " << aThickness;
      EXPECT_EQ(aMaker.MakeOffset().Error(), BRepOffset_FaceOffsetReversed)
        << aJoin << " " << aThickness;
    }
  }
}

// A loft from a 70 x 60 rectangle with R8 corners to a circle of diameter 40, 100 above. Its side
// faces meet tangentially where the sections are smooth and at a few degrees in between, so their
// offsets touch along part of each seam and cannot be intersected along it. The seams are
// classified as at 0.1 rad, whatever the offset distance, and the loft hollows as it would with
// that angle (the faces that meet at an angle all along their edge use the offset's own angle).
TEST(BRepOffsetAPI_MakeThickSolidTest, PartlyTangentLoftSeamsStayTangent)
{
  // The rounded rectangle in the plane y = 0, centred on the y axis. Corner i covers the
  // directions (cos a, sin a) in (x, z) for a from 90 i to 90 (i + 1) degrees; the corner's
  // circle runs (cos t, -sin t) with its axis along y, so that is t from -a1 to -a0.
  const double            aHX = 35.0, aHZ = 30.0, aR = 8.0;
  BRepBuilderAPI_MakeWire aRect;
  const gp_Dir            aY(0.0, 1.0, 0.0);
  const double            aCX[4] = {aHX - aR, -(aHX - aR), -(aHX - aR), aHX - aR};
  const double            aCZ[4] = {aHZ - aR, aHZ - aR, -(aHZ - aR), -(aHZ - aR)};
  for (int i = 0; i < 4; ++i)
  {
    const int     j  = (i + 1) % 4;
    const double  a0 = M_PI_2 * i, a1 = M_PI_2 * (i + 1);
    const gp_Circ aCirc(gp_Ax2(gp_Pnt(aCX[i], 0.0, aCZ[i]), aY, gp_Dir(1.0, 0.0, 0.0)), aR);
    const gp_Pnt  aEnd(aCX[i] + aR * std::cos(a1), 0.0, aCZ[i] + aR * std::sin(a1));
    const gp_Pnt  aNext(aCX[j] + aR * std::cos(a1), 0.0, aCZ[j] + aR * std::sin(a1));
    aRect.Add(BRepBuilderAPI_MakeEdge(aCirc, -a1, -a0).Edge());
    aRect.Add(BRepBuilderAPI_MakeEdge(aEnd, aNext).Edge());
  }
  ASSERT_TRUE(aRect.IsDone());
  const TopoDS_Wire aCircle = BRepBuilderAPI_MakeWire(
                                BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0.0, 100.0, 0.0), aY), 20.0)).Edge())
                                .Wire();
  BRepOffsetAPI_ThruSections aLoft(true, false);
  aLoft.AddWire(aRect.Wire());
  aLoft.AddWire(aCircle);
  aLoft.Build();
  ASSERT_TRUE(aLoft.IsDone());

  // The angle MakeOffset uses for an offset of 2 with tolerance 1e-3.
  const double                anOffsetAngle = 4.0 * std::asin(1.0e-3 / 1.0);
  const auto                  aNbTangent    = [&](const double theAngle) {
    BRepOffset_Analyse anAnalyse(aLoft.Shape(), theAngle);
    int                aNb = 0;
    for (TopExp_Explorer anExp(aLoft.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
    {
      const NCollection_List<BRepOffset_Interval>& aTypes =
        anAnalyse.Type(TopoDS::Edge(anExp.Current()));
      if (!aTypes.IsEmpty() && aTypes.First().Type() == ChFiDS_Tangential)
      {
        ++aNb;
      }
    }
    return aNb;
  };
  const int aNbAt01 = aNbTangent(0.1);
  EXPECT_GT(aNbAt01, 0);
  EXPECT_EQ(aNbTangent(anOffsetAngle), aNbAt01);
}

// Revolved profiles whose spline meets the axis at an angle, so the face of revolution ends in a
// pole that is not smooth: the Y axis 0..70, a lip to x 5, a neck down to y 55.96 and a spline
// back to the origin, revolved about Y, hollowed through its top. Coming down into the origin the
// pole is pointed, and the offset into the body crosses the axis before the face's own pole;
// rising into it (one more point below the axis's end) the pole is dimpled, and that offset stops
// short of the axis. Offsets out of the body do the opposite. Each builds a valid wall.
TEST(BRepOffsetAPI_MakeThickSolidTest, PointedAndDimpledPolesOfRevolutionHollow)
{
  const auto aMakeBody = [](const bool theDimpled) {
    const double aPts[6][2] = {{5.0, 55.95608922829472},
                               {19.499849276526945, 37.86927250803784},
                               {25.0, 25.0},
                               {16.673784163986817, 7.630375803858372},
                               {8.0, -0.4},
                               {0.0, 0.0}};
    occ::handle<NCollection_HArray1<gp_Pnt>> aSplinePts =
      new NCollection_HArray1<gp_Pnt>(1, theDimpled ? 6 : 5);
    for (int i = 0, k = 1; i < 6; ++i)
    {
      if (theDimpled || i != 4)
      {
        aSplinePts->SetValue(k++, gp_Pnt(aPts[i][0], aPts[i][1], 0.0));
      }
    }
    GeomAPI_Interpolate anInterp(aSplinePts, false, 1.0e-6);
    anInterp.Perform();
    BRepBuilderAPI_MakeWire aProfile;
    aProfile.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(0.0, 70.0, 0.0)).Edge());
    aProfile.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 70.0, 0.0), gp_Pnt(5.0, 70.0, 0.0)).Edge());
    aProfile.Add(
      BRepBuilderAPI_MakeEdge(gp_Pnt(5.0, 70.0, 0.0), gp_Pnt(5.0, aPts[0][1], 0.0)).Edge());
    aProfile.Add(BRepBuilderAPI_MakeEdge(anInterp.Curve()).Edge());
    return BRepPrimAPI_MakeRevol(BRepBuilderAPI_MakeFace(aProfile.Wire()).Face(),
                                 gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)))
      .Shape();
  };

  // Thickness (into the body when positive) and the wall's volume, per profile.
  struct Case
  {
    bool   myDimpled;
    double myThickness;
    double myVolume;
  };
  const Case aCases[] = {{false, 0.2, 1597.463},
                         {false, 0.6, 4717.057},
                         {false, 1.2, 9197.432},
                         {false, -1.2, 10162.416},
                         {true, 0.2, 1604.921},
                         {true, 0.6, 4749.591},
                         {true, 1.2, 9267.766},
                         {true, -1.2, 10243.922}};
  for (const Case& aCase : aCases)
  {
    const TopoDS_Shape             aBody = aMakeBody(aCase.myDimpled);
    NCollection_List<TopoDS_Shape> aFacesToRemove;
    for (TopExp_Explorer anExp(aBody, TopAbs_FACE); anExp.More(); anExp.Next())
    {
      BRepAdaptor_Surface aSurf(TopoDS::Face(anExp.Current()));
      if (aSurf.GetType() == GeomAbs_Plane && aSurf.Plane().Location().Y() > 69.9)
      {
        aFacesToRemove.Append(anExp.Current());
      }
    }
    ASSERT_EQ(aFacesToRemove.Extent(), 1);

    BRepOffsetAPI_MakeThickSolid aMaker;
    EXPECT_NO_THROW(aMaker.MakeThickSolidByJoin(aBody,
                                                aFacesToRemove,
                                                -aCase.myThickness,
                                                1.e-3,
                                                BRepOffset_Skin,
                                                false,
                                                false,
                                                GeomAbs_Intersection))
      << aCase.myDimpled << " " << aCase.myThickness;
    ASSERT_TRUE(aMaker.IsDone()) << aCase.myDimpled << " " << aCase.myThickness;
    EXPECT_TRUE(BRepCheck_Analyzer(aMaker.Shape()).IsValid())
      << aCase.myDimpled << " " << aCase.myThickness;
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(aMaker.Shape(), aProps);
    EXPECT_NEAR(aProps.Mass(), aCase.myVolume, 0.05) << aCase.myDimpled << " " << aCase.myThickness;
  }
}

namespace
{
// Bosses of radius 18 at the corners of a triangle with circumradius 24,
// joined by their tangent lines, 25 high, with a through hole of radius 13 in each.
const double THE_BOSS_RADIUS = 18.0;
const double THE_HOLE_RADIUS = 13.0;
const double THE_HEIGHT      = 25.0;

const gp_Pnt THE_CENTERS[3] = {gp_Pnt(-12.0 * std::sqrt(3.0), -12.0, 0.0),
                               gp_Pnt(12.0 * std::sqrt(3.0), -12.0, 0.0),
                               gp_Pnt(0.0, 24.0, 0.0)};

// Prism of the triangle of centres offset by theRadius (rounded at the corners), height THE_HEIGHT.
TopoDS_Shape makeRoundedTriangle(const double theRadius)
{
  BRepBuilderAPI_MakePolygon aPolygon(THE_CENTERS[0], THE_CENTERS[1], THE_CENTERS[2], true);
  const TopoDS_Face          aTriangle = BRepBuilderAPI_MakeFace(aPolygon.Wire(), true);
  BRepOffsetAPI_MakeOffset   anOffset(aTriangle, GeomAbs_Arc);
  anOffset.Perform(theRadius);
  const TopoDS_Face aProfile = BRepBuilderAPI_MakeFace(TopoDS::Wire(anOffset.Shape()), true);
  return BRepPrimAPI_MakePrism(aProfile, gp_Vec(0.0, 0.0, THE_HEIGHT)).Shape();
}

// theShape minus a cylinder of radius theRadius around each centre, through its height.
TopoDS_Shape cutCylinders(const TopoDS_Shape& theShape, const double theRadius)
{
  TopoDS_Shape aResult = theShape;
  for (const gp_Pnt& aCenter : THE_CENTERS)
  {
    const gp_Ax2 anAxis(aCenter.Translated(gp_Vec(0.0, 0.0, -1.0)), gp::DZ());
    aResult = BRepAlgoAPI_Cut(aResult,
                              BRepPrimAPI_MakeCylinder(anAxis, theRadius, THE_HEIGHT + 2.0).Shape())
                .Shape();
  }
  return aResult;
}

double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

int nbSolids(const TopoDS_Shape& theShape)
{
  int aNb = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_SOLID); anExp.More(); anExp.Next())
  {
    ++aNb;
  }
  return aNb;
}

// The bosses minus the pocket the shell leaves: the triangle offset by the boss radius
// minus the thickness, outside the hole walls thickened by the thickness.
double expectedShellVolume(const TopoDS_Shape& theSolid, const double theThickness)
{
  const TopoDS_Shape aPocket = cutCylinders(makeRoundedTriangle(THE_BOSS_RADIUS - theThickness),
                                            THE_HOLE_RADIUS + theThickness);
  return volumeOf(theSolid) - volumeOf(aPocket);
}

// Shells the bosses with their top and bottom faces removed, and checks the result. Without
// those faces, the outer wall and the wall of each hole share no edge.
void checkShellOpenAtBothEnds(const TopoDS_Shape& theSolid,
                              const double        theThickness,
                              const bool          theIntersection,
                              const int           theNbSolids)
{
  SCOPED_TRACE(testing::Message() << "thickness " << theThickness << ", intersection "
                                  << theIntersection);
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  for (TopExp_Explorer anExp(theSolid, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face&        aFace = TopoDS::Face(anExp.Current());
    const BRepAdaptor_Surface aSurf(aFace);
    if (aSurf.GetType() == GeomAbs_Plane
        && aSurf.Plane().Axis().Direction().IsParallel(gp::DZ(), Precision::Angular()))
    {
      aFacesToRemove.Append(aFace);
    }
  }
  ASSERT_EQ(aFacesToRemove.Extent(), 2);

  BRepOffsetAPI_MakeThickSolid aMaker;
  aMaker.MakeThickSolidByJoin(theSolid,
                              aFacesToRemove,
                              -theThickness,
                              1.e-3,
                              BRepOffset_Skin,
                              theIntersection);
  ASSERT_TRUE(aMaker.IsDone());
  const TopoDS_Shape& aResult = aMaker.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());
  EXPECT_EQ(nbSolids(aResult), theNbSolids);
  EXPECT_NEAR(volumeOf(aResult), expectedShellVolume(theSolid, theThickness), 1.e-3);
}
} // namespace

// Below half the wall between a hole and the outside (5), the wall of each hole
// and the outer wall stay apart: the result is four solids.
TEST(BRepOffsetAPI_MakeThickSolidTest, OpenAtBothEnds_WallsApart)
{
  const TopoDS_Shape aSolid = cutCylinders(makeRoundedTriangle(THE_BOSS_RADIUS), THE_HOLE_RADIUS);
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  for (const double aThickness : {1.0, 2.0})
  {
    for (const bool anIntersection : {false, true})
    {
      checkShellOpenAtBothEnds(aSolid, aThickness, anIntersection, 4);
    }
  }
}

// Above it, each hole's wall merges with the outer wall: one solid, with three
// pockets between the holes. The offset walls cross, so this needs the intersection mode.
TEST(BRepOffsetAPI_MakeThickSolidTest, OpenAtBothEnds_WallsMerge)
{
  const TopoDS_Shape aSolid = cutCylinders(makeRoundedTriangle(THE_BOSS_RADIUS), THE_HOLE_RADIUS);
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  checkShellOpenAtBothEnds(aSolid, 3.0, true, 1);
}

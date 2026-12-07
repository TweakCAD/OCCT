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

#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFill_ThruSectionErrorStatus.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_List.hxx>
#include <Precision.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <gp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace
{
//==================================================================================================

TopoDS_Wire makeCapsuleWire(const double theX)
{
  const gp_Circ           aLeft(gp_Ax2(gp_Pnt(theX, 0.0, 0.0), gp::DZ(), gp::DX()), 5.0);
  const gp_Circ           aRight(gp_Ax2(gp_Pnt(theX + 10.0, 0.0, 0.0), gp::DZ(), gp::DX()), 5.0);
  BRepBuilderAPI_MakeWire aWire;
  aWire.Add(BRepBuilderAPI_MakeEdge(aLeft, 0.5 * M_PI, 1.5 * M_PI).Edge());
  aWire.Add(
    BRepBuilderAPI_MakeEdge(gp_Pnt(theX, -5.0, 0.0), gp_Pnt(theX + 10.0, -5.0, 0.0)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aRight, 1.5 * M_PI, 2.5 * M_PI).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(theX + 10.0, 5.0, 0.0), gp_Pnt(theX, 5.0, 0.0)).Edge());
  return aWire.Wire();
}
} // namespace

TEST(BRepOffsetAPI_ThruSectionsTest, RepeatedClosedSectionPreservesGeneratedFaces)
{
  const TopoDS_Wire aFirst = makeCapsuleWire(0.0);
  const gp_Circ     aCircle(gp_Ax2(gp_Pnt(50.0, 0.0, 15.0), gp::DX(), gp_Dir(0.0, 0.0, -1.0)), 3.0);
  const TopoDS_Wire aSecond =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCircle).Edge()).Wire();

  BRepOffsetAPI_ThruSections aLoft;
  aLoft.SetMaxDegree(5);
  aLoft.AddWire(aFirst);
  aLoft.AddWire(aSecond);
  aLoft.AddWire(makeCapsuleWire(90.0));
  aLoft.AddWire(aFirst);
  aLoft.Build();

  ASSERT_TRUE(aLoft.IsDone());
  ASSERT_FALSE(aLoft.Shape().IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
  for (TopExp_Explorer anExp(aFirst, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const NCollection_List<TopoDS_Shape>& aGenerated = aLoft.Generated(anExp.Current());
    ASSERT_FALSE(aGenerated.IsEmpty());
    for (const TopoDS_Shape& aFace : aGenerated)
    {
      ASSERT_FALSE(aFace.IsNull());
      EXPECT_EQ(aFace.ShapeType(), TopAbs_FACE);
    }
  }
}

TEST(BRepOffsetAPI_ThruSectionsTest, UnboundedSectionReturnsFailure)
{
  const TopoDS_Wire aFirst =
    BRepBuilderAPI_MakeWire(
      BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)).Edge())
      .Wire();
  const gp_Lin      aLine(gp_Pnt(0.0, 0.0, 10.0), gp::DX());
  const TopoDS_Edge aFullLine = BRepBuilderAPI_MakeEdge(aLine).Edge();
  const TopoDS_Edge aHalfLine = BRepBuilderAPI_MakeEdge(aLine, 0.0, Precision::Infinite()).Edge();
  for (const TopoDS_Edge& anEdge : std::array<TopoDS_Edge, 2>{aFullLine, aHalfLine})
  {
    const TopoDS_Wire anUnbounded = BRepBuilderAPI_MakeWire(anEdge).Wire();
    for (const bool toCheckCompatibility : std::array<bool, 2>{false, true})
    {
      SCOPED_TRACE(toCheckCompatibility);
      BRepOffsetAPI_ThruSections aLoft;
      aLoft.CheckCompatibility(toCheckCompatibility);
      aLoft.AddWire(aFirst);
      aLoft.AddWire(anUnbounded);
      aLoft.Build();

      EXPECT_FALSE(aLoft.IsDone());
      EXPECT_EQ(aLoft.GetStatus(), BRepFill_ThruSectionErrorStatus_ProfilesInconsistent);
    }
  }
}

TEST(BRepOffsetAPI_ThruSectionsTest, BoundedOpenSectionsBuildFace)
{
  const TopoDS_Edge aFirstEdge =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)).Edge();
  const TopoDS_Edge aLastEdge =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 10.0), gp_Pnt(10.0, 0.0, 10.0)).Edge();
  const TopoDS_Wire aFirst = BRepBuilderAPI_MakeWire(aFirstEdge).Wire();
  const TopoDS_Wire aLast  = BRepBuilderAPI_MakeWire(aLastEdge).Wire();
  for (const bool toCheckCompatibility : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(toCheckCompatibility);
    BRepOffsetAPI_ThruSections aLoft;
    aLoft.CheckCompatibility(toCheckCompatibility);
    aLoft.AddWire(aFirst);
    aLoft.AddWire(aLast);
    aLoft.Build();

    ASSERT_TRUE(aLoft.IsDone());
    ASSERT_FALSE(aLoft.Shape().IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
    TopExp_Explorer anExp(aLoft.Shape(), TopAbs_FACE);
    ASSERT_TRUE(anExp.More());
    anExp.Next();
    EXPECT_FALSE(anExp.More());
  }
}

// A loft between a 40 x 20 rectangle and the same rectangle turned 45 degrees about the loft's
// axis, 60 above, joined with a 5 mm block standing on the first rectangle. Each side plane of the
// block holds the bottom edge of a twisted side face of the loft and cuts that face along a
// ruling too. The block lies in the loft but for slivers at its corners.
TEST(BRepOffsetAPI_ThruSectionsTest, TwistedLoftJoinsBlockOnItsFirstSection)
{
  const auto aRect = [](const double theY, const double theDeg) {
    const double aR = theDeg * M_PI / 180.0;
    const double aCorners[4][2] = {{-20.0, -10.0}, {20.0, -10.0}, {20.0, 10.0}, {-20.0, 10.0}};
    BRepBuilderAPI_MakePolygon aPoly;
    for (const auto& aC : aCorners)
    {
      aPoly.Add(gp_Pnt(aC[0] * std::cos(aR) - aC[1] * std::sin(aR),
                       theY,
                       aC[0] * std::sin(aR) + aC[1] * std::cos(aR)));
    }
    aPoly.Close();
    return aPoly.Wire();
  };
  const auto aVolume = [](const TopoDS_Shape& theShape) {
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(theShape, aProps, 1.0e-9);
    return aProps.Mass();
  };

  BRepOffsetAPI_ThruSections aLoft(true, false);
  aLoft.AddWire(aRect(0.0, 0.0));
  aLoft.AddWire(aRect(60.0, 45.0));
  aLoft.Build();
  ASSERT_TRUE(aLoft.IsDone());
  const TopoDS_Shape aBlock =
    BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(aRect(0.0, 0.0)).Face(), gp_Vec(0.0, 5.0, 0.0))
      .Shape();

  BRepAlgoAPI_Common aCommon(aBlock, aLoft.Shape());
  ASSERT_TRUE(aCommon.IsDone());
  BRepAlgoAPI_Fuse aFuse(aBlock, aLoft.Shape());
  ASSERT_TRUE(aFuse.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFuse.Shape()).IsValid());
  int aNbSolids = 0;
  for (TopExp_Explorer anExp(aFuse.Shape(), TopAbs_SOLID); anExp.More(); anExp.Next())
  {
    ++aNbSolids;
  }
  EXPECT_EQ(aNbSolids, 1);

  const double aLoftVolume = aVolume(aLoft.Shape());
  EXPECT_NEAR(aLoftVolume, 43313.708, 1.0e-3);
  EXPECT_NEAR(aVolume(aCommon.Shape()), 3870.857, 1.0e-3);
  EXPECT_NEAR(aVolume(aFuse.Shape()), aLoftVolume + 4000.0 - aVolume(aCommon.Shape()), 1.0e-3);
}

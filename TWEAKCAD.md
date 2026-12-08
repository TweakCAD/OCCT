# TweakCAD's OCCT

The `tweakcad` branch is the Open CASCADE Technology that
[TweakCAD/occt-wasm](https://github.com/TweakCAD/occt-wasm) builds `@tweakcad/occt-wasm` from:
[andymai/OCCT](https://github.com/andymai/OCCT) at the commit upstream occt-wasm pins, plus the
patches below. The license is OCCT's own (LGPL 2.1 with the OCCT exception, see
`LICENSE_LGPL_21.txt` and `OCCT_LGPL_EXCEPTION.txt`).

Base: `a9620f6` (OCCT V8.0.2 with Andy Aragon's patches), pinned by occt-wasm 5.24.1 to 5.26.0.

## Patches

- **Offset edges count as tangent only within the offset's own angle.**
  `BRepOffset_Analyse` took two curved faces as tangent when `ChFi3d::IsTangentFaces` found them
  G1 within a fixed 0.1 rad, whatever the offset distance, so offset faces meeting at a few
  degrees were never intersected. With Intersection joins a shell then came out invalid (for
  example a turned bottle whose shoulder leaves the wall at 4°). `IsTangentFaces` takes the G1
  angle as an optional argument (0.1 rad by default, so fillets are unchanged), and the offset
  analysis passes its own tangency angle for faces that meet at an angle all along their edge.
  Faces tangent within it somewhere along the edge (a loft's seams between rounded corners and a
  circle) cannot have their offsets intersected along it, so those edges keep 0.1 rad. GTests:
  `BRepOffsetAPI_MakeThickSolidTest.NearlyTangentEdgeIsIntersected`,
  `BRepOffsetAPI_MakeThickSolidTest.PartlyTangentLoftSeamsStayTangent`.
- **An offset that turns a face inside out is refused.**
  `BRepOffset::Surface` reports an elementary face whose offset exceeds its radius as reversed
  or degenerated, but both joins built on it: a cylinder of radius 10 hollowed by 11 came out
  as a valid-looking solid with a radius-1 cylinder on the far side of the axis as its inner
  wall (intersection) or as a bore (arc). The offset now stops with the new error
  `BRepOffset_FaceOffsetReversed`. GTest:
  `BRepOffsetAPI_MakeThickSolidTest.WallThickerThanRadiusIsRefused`.
- **NurbsConvert keeps a seam's own pcurves when they fit the new surface better.**
  When the conversion approximates a surface (an offset of a BSpline surface, for one), the
  result is closed but not periodic, and projecting the seam onto it could put both pcurves on
  a diagonal across the surface, leaving an invalid face. The approximation keeps the
  parametrization, so the edge's own pcurves are kept when they lie closer to the 3D curve.
- **An intersection branch that crosses a restriction lying in the plane is kept.**
  When a plane holds one edge of a ruled surface whose opposite edge crosses the plane, the
  intersection is that edge and the ruling through the crossing point. The ruling was walked,
  then deleted as a duplicate of the edge's restriction line, because the test for a tangent
  zone sampled the segment from each point to the restriction, which runs along the ruling
  itself. A twisted loft fused with a block standing on its first section then lost the loft or
  came out empty, still valid. A tangent zone also has to hold along the restriction now. GTests:
  `GeomAPI_IntSSTest.PlaneHoldingEdgeOfRuledSurfaceAlsoCutsTheRuling`,
  `BRepOffsetAPI_ThruSectionsTest.TwistedLoftJoinsBlockOnItsFirstSection`.
- **Poles of revolution that are not smooth offset in both directions.**
  An offset of a face of revolution whose meridian meets the axis at an angle no longer reaches the
  axis at the face's pole. The pole code extended the offset out of the body and trimmed it into
  the body, but a dimpled pole (the meridian rising into the axis) needs the opposite, so its
  inward offset threw `Standard_OutOfRange`; the choice now follows the geometry. A trimmed pole's
  seam also kept the unbounded range of its new pcurves, and enlarging the face threw
  "Geom_RectangularTrimmedSurface::V parameters out of range" at any inward depth. GTest:
  `BRepOffsetAPI_MakeThickSolidTest.PointedAndDimpledPolesOfRevolutionHollow`.

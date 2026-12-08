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
- **A fillet corner with one tangent edge is taken as OnSame only where the support turns away.**
  The backport of #1642 below reclassifies every corner with exactly one tangent edge, which
  left a fillet on the end arc of an earlier fillet self-intersecting (`bugs modalg_7
  bug27711_1`). The corner is now reclassified only where the fillet's support face fills the
  larger angle between the spine and the tangent edge at the vertex. GTest:
  `BRepFilletAPI_MakeFilletTest.FilletAlongEndOfEarlierFilletMeetingTangentFace`.
- **Right corners of a sweep are cut where the parts meet.**
  A pipe with right corners came out invalid where the path turned sharply at an arc: the two
  parts of a corner, each extended past it, were intersected with each other, and two pipes of
  the same section touch at the corner, so that intersection is degenerate. Each part is now
  extended straight past the corner and cut on its own by one tool through the curve where the
  extended parts meet (the bisecting plane where both run straight, ruled faces where a part is
  curved), and both parts take one part's cut edges. Corners too sharp for that are intersected
  as before. GTest: `BRepOffsetAPI_MakePipeShell_Test.RightCornersAtArcsAreMitred`.
- **A fillet contour through an edge of more than two faces is refused at once.**
  A fillet or chamfer on a tube's rim, where the tube and a floor fused into two solids touching
  along a line, never returned on one of the two rim arcs: following the contour round the
  vertex of that four-face edge, `ReorderFaces` took each edge's other face as the first or last
  of its faces and walked round the vertex for ever. It now refuses such an edge as
  `FaceTangency` already did on the other arc ("only 2 faces"), and a walk that comes back to an
  edge it has crossed. GTest: `BRepFilletAPI_MakeFilletTest.RimWhereBodiesTouchAlongALineIsRefused`.

## Backports

Open pull requests to [Open-Cascade-SAS/OCCT](https://github.com/Open-Cascade-SAS/OCCT), cherry
picked with their authors and GTests. Each goes once upstream merges it or an equivalent.

- **Fillet ending on a face tangent to its support, or where a support seam ends**: backport of
  upstream PR [#1642](https://github.com/Open-Cascade-SAS/OCCT/pull/1642).
- **Fillet end intersection starting from an unset face parameter**: backport of upstream PR
  [#1754](https://github.com/Open-Cascade-SAS/OCCT/pull/1754).
- **Boolean section ends missing a shared tangent vertex**: backport of upstream PR
  [#1853](https://github.com/Open-Cascade-SAS/OCCT/pull/1853).
- **Restriction vertices lost in IntPatch seam decomposition**: backport of upstream PR
  [#1544](https://github.com/Open-Cascade-SAS/OCCT/pull/1544).
- **Offset direction of circular wires**: backport of upstream PR
  [#1760](https://github.com/Open-Cascade-SAS/OCCT/pull/1760).
- **Shell removing faces that leave the rest in several pieces**: backport of upstream PR
  [#1674](https://github.com/Open-Cascade-SAS/OCCT/pull/1674).
- **GeomPlate rejecting a G1 constraint with a null normal** (a stack overflow at loft corner
  fillets): backport of upstream PR [#1756](https://github.com/Open-Cascade-SAS/OCCT/pull/1756).
- **Geom_RectangularTrimmedSurface rejecting non-finite trim parameters**: backport of upstream
  PR [#1757](https://github.com/Open-Cascade-SAS/OCCT/pull/1757).
- **BRepTools_WireExplorer ending at a pcurve too short to step along**: backport of upstream PR
  [#1666](https://github.com/Open-Cascade-SAS/OCCT/pull/1666).
- **BRepCheck_Solid with several shells**: backport of upstream PR
  [#1813](https://github.com/Open-Cascade-SAS/OCCT/pull/1813).
- **A missing pcurve in DoSplitSEAMOnFace**: backport of upstream PR
  [#1535](https://github.com/Open-Cascade-SAS/OCCT/pull/1535).
- **Approx_SameParameter reporting an infinite tolerance for a sample that is not a number**:
  backport of upstream PR [#1844](https://github.com/Open-Cascade-SAS/OCCT/pull/1844).
- **Fillet to cylinders leaving self-intersecting geometry**: backport of upstream PR
  [#1537](https://github.com/Open-Cascade-SAS/OCCT/pull/1537).
- **Edge extended beyond both vertices by fillet ends**: backport of upstream PR
  [#1592](https://github.com/Open-Cascade-SAS/OCCT/pull/1592).
- **Fillet crash on a section around a single vertex**: backport of upstream PR
  [#1730](https://github.com/Open-Cascade-SAS/OCCT/pull/1730). `ChFiDS_FilSpine::ComputeLaw`
  here already raises for a section that covers no edge, so that part of the PR is not taken.

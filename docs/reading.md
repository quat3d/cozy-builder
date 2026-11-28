# Reading list

Published techniques the game uses or plans to use, grouped by area. Code
that implements one cites it in a short comment and lists it here in the
same PR. Engine-side techniques (splines, straight skeleton, springs,
seasons rendering) are in quat-3d's
[`docs/reading/README.md`](https://github.com/tomerab1/quat-3d/blob/master/docs/reading/README.md).

## Procedural building

- P. Müller, P. Wonka, S. Haegler, A. Ulmer, L. Van Gool. *Procedural
  Modeling of Buildings.* SIGGRAPH 2006. CGA split grammar for façades
  (design §5.4).
- P. Wonka, M. Wimmer, F. Sillion, W. Ribarsky. *Instant Architecture.*
  SIGGRAPH 2003. Split grammars and control grammars (design §5.4).
- O. Aichholzer, F. Aurenhammer, D. Alberts, B. Gärtner. *A Novel Type of
  Skeleton for Polygons.* J. UCS 1995. Straight-skeleton roofs (design
  §5.5; implemented in engine R23.1).
- T. Kelly, P. Wonka. *Interactive Architectural Modeling with Procedural
  Extrusions.* ACM TOG 2011. Weighted skeletons for gables and mixed
  pitches (design §5.5).
- T. Luft. *Ivy Generator.* 2007. Ivy growth by surface-adhering random walk
  (design §5.6).
- O. Stålberg. *Organic Towns from Square Tiles.* IndieCade Europe 2019.
  Topology-driven module choice, used for wall junctions (design §5.3).
- A. Opara. *Functional Symbiosis of Art Direction and Proceduralism.*
  CEDEC 2018. Hand-authored rules serving art direction (design §2).

## Cameras, tools and architecture

- D. Holden. *Spring-It-On: The Game Developer's Spring-Roll-Call.* 2021.
  Critically damped springs for the camera rig (design §5.12; engine G15.1).
- J. Nesky. *50 Game Camera Mistakes.* GDC 2014. Builder framing (design
  §5.12).
- E. Gamma, R. Helm, R. Johnson, J. Vlissides. *Design Patterns.* 1994; R.
  Nystrom, *Game Programming Patterns*, "Command". Mementos for undo
  (design §5.13).

## Ambient life (G16.9)

- C. Reynolds. *Flocks, Herds, and Schools: A Distributed Behavioral
  Model.* SIGGRAPH 1987. Bird flocks.

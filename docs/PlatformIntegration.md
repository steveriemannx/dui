# Platform integration rules

dui is an independent cross-platform GUI framework. A desktop can use dui as
its official toolkit without becoming a dependency of the framework. The
[support matrix](PlatformSupport.md) records capabilities; this document
defines how to place and review integration work.

## Choose the owner

| Question | Implementation owner | Example |
| --- | --- | --- |
| Should the same public operation work this way everywhere? | Shared control, layout, rendering or resource subsystem | Invalidate only changed content without losing pixels |
| Is the difference intrinsic to a native API or protocol? | Existing platform backend | Wayland frame callbacks, output scale or text input |
| Is it an opt-in convention of one desktop? | Product profile, theme or a narrow backend adapter | [PolluxOS](platforms/PolluxOS.md) decoration defaults |
| Does it decide system policy, require a privileged service or implement an application workflow? | Downstream desktop or application | Power budgets, account management, notification history |

Apply this decision to each part of a feature. For example, dui can expose
animation timing and cancellation; the desktop chooses when to reduce motion.
Reproduce a shared defect in an independent client before introducing a
product workaround. Do not fork a backend for a difference in defaults.

## Required integration boundaries

- Preserve public semantics across XML, generated C++ and handwritten C++.
  Keep platform types and feature conditionals behind the owning boundary.
  Use existing abstractions before introducing a new public extension point.
- Separate compiled support from runtime availability. Negotiate optional
  protocol versions, handle missing capabilities and release native resources
  on disconnect. Define observable fallback behavior or report unsupported
  operations explicitly. Do not silently weaken security guarantees.
- Keep product resources and optional dependencies out of unrelated builds.
  A clean checkout must configure, build, install and serve independent clients
  without another product checkout, SDK, daemon or private path.
- Review exported definitions and installed resources with the
  [CMake standard](standards/CMake.md). Apply [compatibility rules](Versioning.md)
  to new public APIs and changes to defaults.

## Acceptance and handoff

Describe the concrete benefit and smallest reproducer. Test the affected path,
the feature-disabled path and a representative unaffected configuration. For
shared changes expand to the relevant platforms and development modes under
[Testing](Testing.md). Supply comparable [measurements](Performance.md) for
hot paths, including cost to non-participating clients.

Give downstream maintainers the exact candidate revision, required options,
compatibility notes, fallback behavior and test results. Record downstream
integration results separately from framework tests. The application repository
decides when to adopt a revision; a change here must not update its pins.

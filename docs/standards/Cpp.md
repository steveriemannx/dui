# C++ Engineering Standard

Normative rules for C++ code, module boundaries, ownership, threading and
compatibility in dui. This standard applies to new and modified code. The
existing tree is modernized incrementally: do not perform broad rewrites or
reformatting as part of a focused change.

## Language and baseline

- The project targets **C++20** (`CMAKE_CXX_STANDARD 20`, extensions off in
  `cmake/dui_common.cmake`; public targets declare `cxx_std_20`).
- Supported platforms are Windows, macOS, Linux and FreeBSD. Keep platform
  decisions in platform-specific layers; do not leak native headers or handles
  into common headers.
- Text is **UTF-8** and represented with `std::string`/`std::string_view` (or the
  project's `UTF8String`/`UTF8StringView` aliases) across the codebase. Convert
  explicitly at native boundaries (for example UTF-16 Windows APIs) using the
  existing conversion utilities. Do not reintroduce `DString`, `DUI_T`, or
  platform-dependent string aliases.
- Use the standard library before adding a dependency. New dependencies require
  a demonstrated need, license review and supply-chain documentation as described
  in [SECURITY.md](../../SECURITY.md).

## Formatting and style

- `.editorconfig` and `.clang-format` are the formatting authorities. Apply
  `clang-format` to changed files only; do not bulk-format unrelated code.
- Follow the surrounding code: four-space indentation, braces on their own line
  for functions/classes/namespaces and same-line braces for control statements,
  `PointerAlignment: Left`, names in `ui::`, PascalCase types and methods,
  `m_`-prefixed members and `k`-prefixed constants where the surrounding module
  uses them.
- Use standard C++ casts and avoid C-style casts in new code. Keep includes
  grouped and ordered as in the surrounding file; prefer forward declarations in
  headers where ownership and lifetime remain clear.
- Write comments that explain intent, invariants, ownership and non-obvious
  platform behavior. Use English only. Remove comments that merely restate code.

## Modern C++ rules for new and modified code

- Prefer the simplest abstraction that enforces the required invariants
  without extra runtime work. Keep changes local to the problem being solved.
  A traditional implementation that is safe, clear and efficient does not
  need rewriting merely because adjacent code changes. Known lifetime
  defects still require correction.
- Prefer RAII and value semantics. Use `std::unique_ptr`/`std::shared_ptr` (or the
  project's existing smart-pointer and weak-reference types) for ownership.
  New owning raw pointers, raw `new`/`delete` and manual resource cleanup are not
  acceptable unless wrapping an external C API that requires it.
- Make ownership explicit: a raw pointer or reference parameter/field is
  non-owning unless documented otherwise; state its lifetime precondition at the
  declaration or in the owning type. Do not store a reference or raw pointer to an
  object whose lifetime is shorter than the holder.
- Use `enum class`, `override`, `final` where correct, `nullptr`, `const`,
  `constexpr`, `noexcept` on non-throwing primitives/accessors, and `[[nodiscard]]`
  on functions whose ignored result is a bug.
- Prefer `std::optional`, `std::variant`, `std::span` and `std::string_view` over
  sentinel values, type tags, pointer-plus-length pairs and unnecessary copies.
  A `std::string_view` or `std::span` must not outlive the storage it views.
- Prefer `using` to `typedef`, range-for and algorithms to hand-written loops when
  they are clearer, and `if constexpr` over tag dispatch where appropriate. Avoid
  clever template metaprogramming and concepts that do not improve readability or
  diagnostics.
- Avoid new preprocessor macros for constants, control flow or type aliases; use
  typed constants, inline functions and templates. Keep existing compatibility
  macros only where required by public headers.
- Mark deprecated APIs with `[[deprecated("use ... instead")]]` and follow the
  deprecation policy in [docs/Versioning.md](../Versioning.md).

## Module boundaries

Public headers live under `include/dui/`; implementation details live under
`src/`. The public header hierarchy is part of the interface and must stay
`#include "dui/..."`-compatible.

| Area | Responsibility |
| --- | --- |
| `Core` | Base types, strings/encoding utilities, geometry, window/control/box foundations, callbacks/weak references, managers, message loops and platform window abstractions |
| `Layout` | Layout algorithms and layout containers |
| `Box` | Container and virtual-list controls built on `Core` and `Layout` |
| `Control` | Standard controls and control-specific support headers |
| `Image` and `Animation` | Image loading/decoding, image resources and animation playback |
| `Render` | Renderer interfaces (`IRender`, fonts, bitmaps, pens, brushes, paths, matrices) independent of a concrete backend |
| `RenderSkia` | Skia backend implementation and Skia-specific helpers |
| `Utils` | Application helpers, logging, platform utilities and window base classes |
| `Binding` | Optional data-binding/MVVM module, built only when enabled |
| `CEFControl` and `WebView2` | Optional browser-control integrations, built only when the corresponding feature is enabled |

Rules:

- A public header must be self-contained and compile after including only
  `dui/dui.h` or the documented feature header. Do not include `src/` internals
  from public headers.
- Depend on abstractions, not concrete backends: common UI code uses the `Render`
  interfaces rather than calling Skia directly; platform behavior belongs in
  platform-specific source files selected by the build.
- Keep optional modules optional. Guard optional feature code with the existing
  build/config switches and ensure the library and tests still build with the
  module disabled.
- Fix a shared defect in the layer that owns the behavior. Do not compensate in
  individual controls, themes, examples or backends.
- Prefer extending an existing abstraction or manager over adding a parallel one.
  Split oversized files/classes only when a clear seam and testable boundary
  exists.

## Ownership and incremental migration

These rules apply to new code and to ownership paths changed in existing code.
The migration target is zero unsafe raw pointers: every resource has a defined
owner and every access stays within its valid lifetime. Safe borrows and
documented interoperability boundaries are valid end states.

- Prefer values. For one dynamically allocated owner, use `std::unique_ptr`
  and `std::make_unique`. Owning factories return an owner by value. Use
  `std::shared_ptr` only when independent owners must extend the same lifetime;
  explain why, prefer `std::make_shared` and break cycles with weak observers.
  Never create a second owning control block from a borrowed pointer.
- New public APIs must express ownership in their types. For synchronous
  access without retention, borrow the object rather than copying its shared
  owner. Prefer `std::span` for contiguous buffers and `std::string_view` for
  borrowed text when the source outlives the view. Keep native pointer and
  `void*` conversions inside adapters unless a public interop contract requires them.
- Use `T&` for required borrows and `T*` for optional borrows. State what
  invalidates a stored borrow. Use a checked weak handle if the observer can
  outlive the object. Document the owner and invalidation conditions of each
  new raw-pointer member at its declaration or in the owning type. Do not
  convert observers to owners to hide lifetime bugs.
- Wrap native resources immediately in RAII with the matching deleter and
  required release thread. Use `get()` for a temporary borrow. Use `release()`
  only at a documented ownership-transfer boundary, never for observation.
  Never retain a `get()` result across owner destruction, replacement or
  potentially destructive callbacks without revalidating its lifetime.
  If adoption can fail, specify who owns the resource on failure and keep it
  guarded until transfer succeeds.
- In hot paths, avoid unnecessary allocations, shared-owner copies, weak
  promotions, indirection and extra traversals. Before adding parallel
  containers, explain why a single representation is insufficient and assess
  synchronization, storage and bulk-operation costs. Keep required lifetime
  checks across reentrant calls. Follow the
  [ownership performance rules](../Performance.md#ownership-migrations).
- Migrate the affected acquisition, transfer and cleanup paths together.
  Preserve public API/ABI commitments with narrow compatibility adapters;
  keep legacy ownership conventions out of new internals. When migration is
  blocked, document the constraint, current owner and follow-up in the review.
  Do not add new manual ownership to match surrounding legacy code.

### Ownership and access interfaces

Support both raw and smart pointer callers with one implementation per
operation. Do not add a build switch or a second lifetime manager for raw
pointer callers. Separate the decision to retain an object from the work
performed on it.

- For synchronous work that does not retain an object, accept `T&`, `T*`
  or `std::span<T>` as appropriate, using const access where possible.
  Smart pointer callers can dereference or use `get()` while retaining the
  owner. Do not require downstream layout, rendering, painting, hit testing,
  animation or text code to know how an object is owned.
- Add convenience overloads only when they improve usability or compatibility.
  Forward to the same core operation. Do not copy a `shared_ptr` just to
  invoke a synchronous helper. Keep a strong owner when the call itself
  could otherwise invalidate the borrow.
- For shared resources, provide direct borrowed access when a manager or
  caller guarantees validity for the entire operation. Document the guarantee,
  including eviction, replacement, thread and reentrancy constraints. If it
  cannot be made, use an owning result or scoped access instead.
- For weak observers, acquire a strong guard with `lock()` once per stable
  scope, handle expiration, and keep the guard alive through the last access.
  Never return a pointer from a temporary `lock()`. A checked non-owning
  handle does not pin its target; revalidate after possible invalidation.
  Deferred work must establish its own lifetime protection.
- Legacy adopting APIs and smart pointer transfers must converge on the
  same storage and cleanup logic. Document who owns the object on success
  and rejection for each entry point. Never adopt a borrow or construct
  another owner from `get()`.

For new paired APIs, prefer names that identify the contract. These are
conventions, not a requirement to add every variant or rename existing APIs.

| Intent | Preferred name | Contract |
| --- | --- | --- |
| Borrow | `GetXxx`, `FindXxx` | Reference or nullable pointer; no transfer |
| Create or detach an owner | `CreateXxxOwned`, `DetachOwnedItem` | Return `std::unique_ptr<T>` |
| Acquire shared lifetime | `AcquireXxx` | Return `std::shared_ptr<T>` when sharing is required |
| Observe possible expiration | `ObserveXxx` | Return a weak pointer or checked framework handle |
| Transfer into a container | `AddOwnedItem` | Accept `std::unique_ptr<T>` by value |
| Register a borrow | `AddBorrowedItem` | Accept a non-owning pointer or reference |

### Control trees

- A parent exclusively owns its children by default. Represent borrowed
  children separately from owned children in new designs. A popup borrowing
  an existing child must not destroy it or leave a stale parent or observer.
  Do not introduce runtime deletion flags to encode ownership.
- For new APIs, insertion transfers an owner on success, removal destroys
  an owned child, and detachment returns the owner and clears the parent link.
  Removing a borrow only unlinks it. Document rejection and reparenting
  semantics. Preserve existing raw-pointer contracts until callers migrate.

## Lifetime, callbacks and teardown

- Make object ownership and destruction order explicit. Window and control trees
  are owned by the framework; use the existing `SharePtr`, `WeakCallback`,
  `WeakFlag`/`ControlPtrT` mechanisms for shared and observed lifetimes rather
  than inventing another reference-counting scheme.
- A callback or event handler must not run after its owner has been destroyed.
  Validate weak references and cancellation before dispatch; be careful when a
  handler removes another callback or destroys the dispatching object during
  dispatch.
- Do not capture an unguarded `this` in deferred work. Use a checked weak
  callback or guarantee cancellation and completion before destruction.
  Scope subscriptions to the subscriber's lifetime and make disconnection
  safe during dispatch. Revalidate before accessing state after a callback
  that can destroy the owner.
- Cancellation and shutdown must be idempotent and safe to repeat. Stop and join
  worker threads, cancel timers and release resources in a defined order; do not
  detach a thread that can outlive its owner.
- Check failure paths, partial initialization rollback and cleanup as carefully as
  the success path. Resource loading, XML parsing, image decoding and platform
  initialization can fail; report errors through the established error/logging
  channels instead of returning silently or aborting.

## Threading and UI-thread affinity

- UI objects (windows, controls, layout, rendering state, themes and most global
  managers) are affine to the UI thread unless a specific API documents
  otherwise. Never mutate UI state from a worker thread; marshal work back to the
  UI thread through the framework's message/post mechanism.
- Shared state accessed across threads must use explicit synchronization
  (`std::mutex`, atomics, thread-safe queues) and a documented ownership or
  locking rule. Do not rely on incidental timing or `volatile` for synchronization.
- Avoid blocking the UI thread on I/O, image decoding, resource downloads or lock
  contention. Existing asynchronous paths (for example image decoding and worker
  threads) must remain cancellable and must report failures back safely.
- Take care with static initialization and teardown. Function-local statics are
  thread-safe and used by existing singleton managers; do not disable that
  guarantee. Do not access destroyed singletons from static destructors or
  detached worker threads.
- New synchronization must be covered by a focused concurrency/teardown test where
  practical, and reviewed with the sanitizer expectations in
  [docs/Testing.md](../Testing.md).

## Warnings and static checks

- MSVC is built with `/W4`; GCC/Clang use `-Wall -Wextra` and related flags. The
  current build does not use `-Werror` or run `clang-tidy`; enabling stricter
  blocking analysis is a roadmap item, not a current guarantee.
- New and modified code should introduce no new compiler warnings on the affected
  platforms. Suppress a warning only with a narrow, justified suppression, never
  by disabling a warning globally.
- Keep `compile_commands.json` usable for local static analysis
  (`CMAKE_EXPORT_COMPILE_COMMANDS` is enabled for single-config generators).

## Compatibility

Public API, ABI, resource/XML schema and package compatibility follow
[docs/Versioning.md](../Versioning.md). When changing a public header, build
option, resource format or install layout, update the affected documentation and
call out source/ABI impact and migration notes in the pull request. Prefer adding
an overload or a new API over silently changing the behavior of an existing one.

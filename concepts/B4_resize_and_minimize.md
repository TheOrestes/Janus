# B4: Resize and minimize

**Milestone:** B4. **Old-engine mistake it fixes:** KNOWLEDGE_BASE §6.6, where resize was logged and never implemented.

## The problem

The swapchain's back buffers have a fixed pixel size. If the window changes size and we don't resize them, the OS stretches the old image (blurry or wrong aspect ratio). When the window is minimized, its size is 0x0, which is not a valid swapchain size.

## The design

1. **Detect.** Each frame, `main` asks `Window::GetFramebufferSize` for the size in pixels. GLFW reports a minimized window as 0x0.
   - We poll once per frame and don't use a resize callback. A callback would run in the middle of `PollEvents`, possibly while a frame is half-built.
   - Pixels, not screen units: on high-DPI displays the two differ, and the swapchain is measured in pixels.
2. **Minimized (0x0).** There's nothing to draw. Call `Window::WaitEvents` (`glfwWaitEvents`), which sleeps until the OS sends an event, and `continue`. Without it the loop would spin a CPU core at 100%.
3. **Size changed.** `Swapchain::Resize(w, h)` does nothing if the size is unchanged, so `main` can call it every frame. Otherwise, in this order:
   1. `Core::WaitIdle()`. Up to 2 frames in flight may still be drawing into the old buffers, and a single wait on the current slot's fence would not cover both.
   2. Release every `G_pBackBuffers[i]`.
   3. `ResizeBuffers(count, w, h, format, 0)`.
   4. Fetch the new buffers and rewrite their RTVs.

## Why each piece is the way it is

- **Release all references first.** `ResizeBuffers` destroys the old textures. If any `ID3D12Resource*` from `GetBuffer` is still alive, it fails with `DXGI_ERROR_INVALID_CALL`. The RTV descriptors don't count: they are plain data, not references.
- **Keep the RTV heap.** Only the descriptors inside it are rewritten. Creating a new heap on every resize would leak the old one. This is why `CreateBackBufferViews` was split into `CreateRtvHeap` (once) and `FetchBackBuffers` (every resize).
- **Frame code is untouched.** Slot index, allocators and fence values don't depend on the swapchain size, and DXGI resets the current back-buffer index itself.

## Pitfalls

- A leftover reference to a back buffer fails the resize.
- `ResizeBuffers` with 0 width or height is invalid, so minimized must be handled before it.
- DXGI errors come through the **DXGI** info queue, not the D3D12 one. Our break-on-error is set on the D3D12 queue, so the failing HRESULT caught by `JN_CHECK_HRESULT` is what actually stops us.
- The same rule returns in B8 (depth buffer): anything sized to the window has to be released before, and recreated after, a resize.

## Self-check (answered)

**Why does the debug layer complain at the leaked reference in `ResizeBuffers` and not at a later draw?**
`ResizeBuffers` has the precondition "the swapchain holds the only references to its buffers". That is the call that needs to free them, so it is where the rule is checked and reported. By the time of a later draw it would be too late: either the resize was refused, or a dangling pointer exists that nothing could diagnose cleanly.

**Why `WaitIdle` and not only the current frame's fence?**
Both frames in flight may reference the back buffers. `WaitIdle` signals the next fence value and waits for it, which covers all earlier work on the queue.

## Tested

Drag-resize, a 408x802 sliver, maximize (3840x2137), and restore all log `Swapchain resized to WxH` with no D3D12 errors. Minimize and restore: not yet confirmed (CPU idle while minimized).

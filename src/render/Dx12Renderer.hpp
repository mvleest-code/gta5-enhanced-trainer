#pragma once

namespace trainer::render {

// Installs render-only hooks (IDXGISwapChain::Present/Present1/ResizeBuffers/
// ResizeBuffers1 and ID3D12CommandQueue::ExecuteCommandLists) using MinHook.
// Called once from the script thread after the session became StoryReady.
// Returns false (and leaves the game untouched) on any failure.
bool install();
void uninstall();

} // namespace trainer::render

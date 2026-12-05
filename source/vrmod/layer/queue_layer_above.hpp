#pragma once
// A layer above this one that holds a per-queue mutex across the whole of every queue call it passes down
// (2026-12-05: OFXR Bridge's Vulkan implicit layer, OFXR_vulkan_queue_layer.dll - frame generation for OpenXR, which players
// run beside the mod; its source: src/vulkan_layer/vulkan_queue_layer.cpp, a std::mutex per VkQueue around vkQueueSubmit,
// vkQueueSubmit2, vkQueueWaitIdle, vkQueueBindSparse and vkQueuePresentKHR, held while the call goes on down the chain).
// This layer works inside the game's vkQueuePresentKHR and vkQueueSubmit (the plate's picture, the desktop mirror, the UI
// glyphs). Its own submissions there went through the public entry point (vulkan-1.dll, the mod's own function tables), so
// they came to that layer again and took the same mutex on the same thread: std::system_error "resource deadlock would
// occur" (Mock 20261205-041418, screen_xr_failed with the stack: save -> OFXR_vulkan_queue_layer -> msvcp140 lock).
// Inside a queue call the queue is already held for this thread, so with such a layer in the device's chain a submission
// made there goes on from this layer down. Without it, nothing changes.
#include <atomic>
namespace queueLayerAbove {
using Serialized = uint32_t(VKAPI_CALL*)(VkDevice);
inline std::atomic<int> told{0};
// True when OFXR's queue layer is loaded and serialises this device's queues (its own export says whether the device's
// chain has it: a loaded module alone does not prove that).
// (12-05, Mock 20261205-042348: with the module's export alone the answer was never yes - why is written once, and a loaded
// module counts: as an implicit layer it is in the chain of every Vulkan device of the process.)
inline bool holdsQueues(VkDevice device) noexcept {
    const auto module = GetModuleHandleW(L"OFXR_vulkan_queue_layer.dll");
    const auto f = module ? reinterpret_cast<Serialized>(GetProcAddress(module, "OFXR_vulkanQueueDeviceSerialized")) : nullptr;
    if (told.exchange(1) == 0)
        try { note("queue_layer_above", "\"ofxr_queue_layer_loaded\":" + std::string(module ? "true" : "false") + ",\"export\":" + std::string(f ? "true" : "false") +
                   ",\"device_serialized\":" + std::to_string(f && device ? f(device) : 0) +
                   (module ? ",\"submissions_inside_queue_calls\":\"from this layer down\",\"plate_frame\":\"after the next acquire\"" : "")); } catch (...) {}
    return module && device;
}
// A submission this layer makes from inside one of the game's queue calls (present, submit).
inline VkResult submitInside(PFN_vkQueueSubmit publicSubmit, VkDevice device, VkQueue queue, uint32_t count, const VkSubmitInfo* submits, VkFence fence) {
    if (holdsQueues(device)) return deviceFn<PFN_vkQueueSubmit>(queue, "vkQueueSubmit")(queue, count, submits, fence);
    return publicSubmit(queue, count, submits, fence);
}
}

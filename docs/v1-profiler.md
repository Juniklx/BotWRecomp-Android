# V1 profiler (experimental)

Enable with BOTW_PROFILE=1 in the launcher's environment. Default off. The engine only is modified; the APK wrapper must point at this engine commit and build locally from the user's own dump.

- [V1-CPU]: procfs thread CPU time deltas (100% = one logical core), top ten matched threads; last_cpu is a snapshot, not residency. New/exited threads are excluded from delta totals. First sample establishes baseline.
- [V1-GPU]: timestamp span per completed Vulkan command buffer, summed over report windows; not GPU utilization or frame time. Spans can include internal waits, overlap or cross windows. Missing samples counted. Timestamp support checked for the graphics queue. Read only after existing fence signals, no extra wait. CPU submit field measures wall time inside vkQueueSubmit, fence field measures wall time inside existing vkWaitForFences. No rendering or synchronization policy changes.
- [V1]: requested render scale and FPS. Auto scale is resolved by existing runtime log.

Baseline S24 FE (historical, not equal-scene controlled): 360p 33.9 FPS, 720p 29.0 FPS, 1440p 12.3 FPS. Run each resolution with identical save/camera and driver, target 60, warm cache, fixed cooling. Capture at least 60 s with profiler off and on to quantify overhead. No performance claim until tested. Do not distribute generated guest code or APK.

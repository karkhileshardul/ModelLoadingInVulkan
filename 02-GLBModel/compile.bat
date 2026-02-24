rem Vk.obj

rem Vk.exe

cl.exe /c /EHsc /I C:\VulkanSDK\Vulkan\Include Vk.cpp

link.exe Vk.obj  /LIBPATH:C:\VulkanSDK\Vulkan\Lib user32.lib gdi32.lib kernel32.lib /SUBSYSTEM:WINDOWS


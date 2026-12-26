// macOS: renderers present to a CAMetalLayer, which the window's content view owns.

#include "native.hpp"

#include "glfw.hpp"

#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

#import <AppKit/AppKit.h>
#import <QuartzCore/CAMetalLayer.h>

namespace bytee::platform::detail {

NativeHandle attach_native(GLFWwindow* window) {
    @autoreleasepool {
        NSWindow* ns_window = glfwGetCocoaWindow(window);
        NSView* view = [ns_window contentView];
        CAMetalLayer* layer = [CAMetalLayer layer];
        layer.contentsScale = [ns_window backingScaleFactor]; // full resolution on Retina screens
        [view setWantsLayer:YES];
        [view setLayer:layer]; // the view retains it
        return MetalHandle{.layer = layer};
    }
}

void update_native_scale(const NativeHandle& handle, float scale) {
    if (const auto* metal = std::get_if<MetalHandle>(&handle)) {
        static_cast<CAMetalLayer*>(metal->layer).contentsScale = static_cast<CGFloat>(scale);
    }
}

} // namespace bytee::platform::detail

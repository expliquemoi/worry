#import <Cocoa/Cocoa.h>

/* Worry for macOS (Catalina 10.15+): first native shell of the desktop port.
 * It opens a real Cocoa window. The shared streaming engine is not wired to
 * this shell yet: no game streaming happens here. */

static NSTextField *label(NSString *text, CGFloat x, CGFloat y, CGFloat w, CGFloat h, CGFloat size, BOOL bold)
{
    NSTextField *l = [[NSTextField alloc] initWithFrame:NSMakeRect(x, y, w, h)];
    [l setStringValue:text];
    [l setEditable:NO];
    [l setSelectable:YES];
    [l setBezeled:NO];
    [l setDrawsBackground:NO];
    [l setFont:[NSFont systemFontOfSize:size weight:bold ? NSFontWeightBold : NSFontWeightRegular]];
    return l;
}

static NSButton *button(NSString *title, CGFloat x, CGFloat y, CGFloat w, SEL action, id target)
{
    NSButton *b = [[NSButton alloc] initWithFrame:NSMakeRect(x, y, w, 32)];
    [b setTitle:title];
    [b setBezelStyle:NSBezelStyleRounded];
    [b setTarget:target];
    [b setAction:action];
    return b;
}

@interface WorryDelegate : NSObject <NSApplicationDelegate>
@end

@implementation WorryDelegate

- (void)openReleases:(id)sender
{
    (void)sender;
    [[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://github.com/expliquemoi/worry/releases"]];
}

- (void)openReadme:(id)sender
{
    (void)sender;
    [[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://github.com/expliquemoi/worry#readme"]];
}

- (void)applicationDidFinishLaunching:(NSNotification *)note
{
    (void)note;
    NSRect frame = NSMakeRect(0, 0, 760, 440);
    NSWindow *window = [[NSWindow alloc] initWithContentRect:frame
                                                   styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable)
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    [window setTitle:@"Worry"];
    [window center];

    NSView *view = [window contentView];

    [view addSubview:label(@"Worry", 40, 330, 680, 56, 40, YES)];
    [view addSubview:label(@"Cloud gaming for your handheld. Native macOS version for macOS Catalina 10.15 and later.",
                           40, 292, 680, 24, 15, NO)];
    [view addSubview:label(@"Preview shell: this window and the build pipeline work, but the streaming engine (GeForce NOW, Xbox, Steam Link) and the Game Boy Retro mode are not ported to macOS yet.",
                           40, 220, 680, 56, 13, NO)];
    [view addSubview:label(@"Builds for New 3DS, PS Vita and Android are available on the Releases page.",
                           40, 184, 680, 24, 13, NO)];

    [view addSubview:button(@"Releases", 40, 120, 130, @selector(openReleases:), self)];
    [view addSubview:button(@"README", 182, 120, 130, @selector(openReadme:), self)];

    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender
{
    (void)sender;
    return YES;
}

@end

int main(int argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        WorryDelegate *delegate = [[WorryDelegate alloc] init];
        [app setDelegate:delegate];
        [app run];
    }
    return 0;
}

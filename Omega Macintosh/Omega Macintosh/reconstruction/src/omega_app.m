#import <Cocoa/Cocoa.h>

@interface OmegaAppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic) NSTextView *status;
@end

@implementation OmegaAppDelegate

- (void)applicationDidFinishLaunching:(NSNotification *)notification
{
    NSWindow *window;
    NSTextField *title;
    NSButton *runButton;
    NSScrollView *scroll;
    NSMenu *mainMenu = [[NSMenu alloc] initWithTitle:@"OMEGA"];
    NSMenuItem *osiItem = [[NSMenuItem alloc] initWithTitle:@"Organization of Strategic Intelligence"
                                                     action:nil keyEquivalent:@""];
    [mainMenu addItem:osiItem];
    [NSApp setMainMenu:mainMenu];

    /* Original WIND resource: 480 x 300 main window. */
    window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 480, 300)
                                         styleMask:(NSWindowStyleMaskTitled |
                                                    NSWindowStyleMaskClosable |
                                                    NSWindowStyleMaskMiniaturizable)
                                           backing:NSBackingStoreBuffered
                                             defer:NO];
    [window setTitle:@"OMEGA"];
    [window center];

    title = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 250, 440, 28)];
    [title setStringValue:@"OMEGA — Neural Cybertank Simulation"];
    [title setFont:[NSFont boldSystemFontOfSize:18]];
    [title setBezeled:NO];
    [title setEditable:NO];
    [title setDrawsBackground:NO];
    [[window contentView] addSubview:title];

    scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(20, 62, 440, 170)];
    [scroll setHasVerticalScroller:YES];
    self.status = [[NSTextView alloc] initWithFrame:[[scroll contentView] bounds]];
    [self.status setEditable:NO];
    [self.status setFont:[NSFont userFixedPitchFontOfSize:12]];
    [self.status setString:@"Reconstruction app shell ready.\n\n"
                           "The CCL VM and scheduler are compiled and tested.\n"
                           "Use the host runner to execute a real .TNK fixture.\n\n"
                           "UI rendering, menus, combat, and file workflows are\n"
                           "being reconstructed from the Macintosh executable."];
    [scroll setDocumentView:self.status];
    [[window contentView] addSubview:scroll];

    runButton = [[NSButton alloc] initWithFrame:NSMakeRect(20, 18, 150, 28)];
    [runButton setTitle:@"Run ALPHA fixture"];
    [runButton setBezelStyle:NSBezelStyleRounded];
    [runButton setTarget:self];
    [runButton setAction:@selector(runFixture:)];
    [[window contentView] addSubview:runButton];

    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (void)runFixture:(id)sender
{
    (void)sender;
    [self.status setString:@"ALPHA.TNK selected.\n\n"
                           "The integrated C scheduler has already validated\n"
                           "its first nested DO instructions against this file.\n\n"
                           "Interactive execution will be enabled after the\n"
                           "remaining combat opcode and world callbacks are\n"
                           "reconstructed from Ghidra."];
}

@end

int main(int argc, const char *argv[])
{
    @autoreleasepool {
        NSApplication *application = [NSApplication sharedApplication];
        OmegaAppDelegate *delegate = [[OmegaAppDelegate alloc] init];
        [application setDelegate:delegate];
        [application run];
    }
    return 0;
}

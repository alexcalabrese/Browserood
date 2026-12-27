// What Browserood needs from macOS that Blood's ui doesn't offer: links from other apps, the menu
// bar icon, the default browser and the pointer's place. Everything here runs on the main thread,
// inside ui's event pump, except where noted. src/system.blood declares the same functions.
#import <AppKit/AppKit.h>

void browserood_make_default(void);
uint32_t browserood_resident(void);

enum { COMMAND_NONE = 0, COMMAND_RESTORE = 1, COMMAND_QUIT = 2 };

@interface BrowseroodAgent : NSObject <NSMenuDelegate>
@end

static BrowseroodAgent *g_agent;
static NSStatusItem *g_item;
static NSMenuItem *g_default_item;
static NSMutableArray<NSData *> *g_urls;
static pid_t g_front;
static uint32_t g_command = COMMAND_NONE;

// Links waiting to be shown; more than this and the oldest go.
static const NSUInteger MAX_URLS = 16;

// Ends ui's wait for the next event. ui ignores events of this type.
static void wake(void) {
    [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint
                                   modifierFlags:0 timestamp:0 windowNumber:0 context:nil
                                         subtype:0 data1:0 data2:0]
             atStart:NO];
}

static BOOL is_default(void) {
    NSURL *app = [NSWorkspace.sharedWorkspace URLForApplicationToOpenURL:[NSURL URLWithString:@"https://example.com"]];
    return app && [[NSBundle bundleWithURL:app].bundleIdentifier isEqualToString:NSBundle.mainBundle.bundleIdentifier];
}

static void note_front(NSRunningApplication *app) {
    if (app.processIdentifier > 0 && app.processIdentifier != getpid()) g_front = app.processIdentifier;
}

@implementation BrowseroodAgent
- (void)getURL:(NSAppleEventDescriptor *)event withReply:(NSAppleEventDescriptor *)reply {
    (void)reply;
    NSData *url = [[event paramDescriptorForKeyword:keyDirectObject].stringValue dataUsingEncoding:NSUTF8StringEncoding];
    if (url.length == 0) return;
    if (g_urls.count == MAX_URLS) [g_urls removeObjectAtIndex:0];
    [g_urls addObject:url];
    wake();
}
- (void)activated:(NSNotification *)note {
    note_front(note.userInfo[NSWorkspaceApplicationKey]);
}
- (void)restore:(id)sender { (void)sender; g_command = COMMAND_RESTORE; wake(); }
- (void)quit:(id)sender { (void)sender; g_command = COMMAND_QUIT; wake(); }
- (void)makeDefault:(id)sender { (void)sender; browserood_make_default(); }
- (void)menuNeedsUpdate:(NSMenu *)menu {
    (void)menu;
    BOOL mine = is_default();
    g_default_item.state = mine ? NSControlStateValueOn : NSControlStateValueOff;
    g_default_item.title = mine ? @"Default browser" : @"Set as default browser";
    g_default_item.action = mine ? nil : @selector(makeDefault:);
}
@end

static void add_item(NSMenu *menu, NSString *title, SEL action) {
    [menu addItemWithTitle:title action:action keyEquivalent:@""].target = g_agent;
}

// Whether this is the app bundle, which stays in the background. A bare binary shows one link.
uint32_t browserood_resident(void) { return NSBundle.mainBundle.bundleIdentifier != nil; }

// Starts taking links. Call it before the first window, so the link that launched the app isn't
// missed, and again after it, when AppKit has set up its own handlers and the menu bar is there.
void browserood_start(void) {
    @autoreleasepool {
        if (!g_agent) {
            g_agent = [[BrowseroodAgent alloc] init];
            g_urls = [NSMutableArray array];
            note_front(NSWorkspace.sharedWorkspace.frontmostApplication);
            [NSWorkspace.sharedWorkspace.notificationCenter addObserver:g_agent selector:@selector(activated:)
                                                                   name:NSWorkspaceDidActivateApplicationNotification object:nil];
        }
        [NSAppleEventManager.sharedAppleEventManager setEventHandler:g_agent
                                                         andSelector:@selector(getURL:withReply:)
                                                       forEventClass:kInternetEventClass
                                                          andEventID:kAEGetURL];
        if (!NSApp || g_item || !browserood_resident()) return;
        NSMenu *menu = [[NSMenu alloc] init];
        menu.delegate = g_agent;
        menu.autoenablesItems = YES;
        add_item(menu, @"Restore recently closed URL", @selector(restore:));
        [menu addItem:NSMenuItem.separatorItem];
        add_item(menu, @"Set as default browser", @selector(makeDefault:));
        g_default_item = menu.itemArray.lastObject;
        [menu addItem:NSMenuItem.separatorItem];
        add_item(menu, @"Quit", @selector(quit:));
        g_item = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
        NSImage *icon = [NSImage imageWithSystemSymbolName:@"globe" accessibilityDescription:@"Browserood"];
        icon.template = YES;
        g_item.button.image = icon;
        g_item.button.toolTip = @"Browserood";
        g_item.menu = menu;
    }
}

// The length of the oldest waiting link, or 0 when there is none. Copies it to `out` and drops it
// only if it fits.
uint64_t browserood_next_url(uint8_t *out, size_t n) {
    NSData *url = g_urls.firstObject;
    if (!url) return 0;
    if (out && url.length <= n) {
        [url getBytes:out length:url.length];
        uint64_t len = url.length;
        [g_urls removeObjectAtIndex:0];
        return len;
    }
    return url.length;
}

uint32_t browserood_next_command(void) {
    uint32_t c = g_command;
    g_command = COMMAND_NONE;
    return c;
}

// The process id of the last other app that was in front, or 0 when unknown. Opening a link can
// bring this app to the front before the link arrives, so the current one won't do.
int32_t browserood_front_app(void) { return g_front; }

// Asks macOS to make this app the default browser. macOS asks the user, who may refuse.
void browserood_make_default(void) {
    if (!browserood_resident()) return;
    NSURL *app = NSBundle.mainBundle.bundleURL;
    [NSWorkspace.sharedWorkspace setDefaultApplicationAtURL:app toOpenURLsWithScheme:@"http" completionHandler:^(NSError *error) {
        // Not on the main thread. Asking for https too after a refusal would only ask twice.
        if (error) return;
        [NSWorkspace.sharedWorkspace setDefaultApplicationAtURL:app toOpenURLsWithScheme:@"https" completionHandler:^(NSError *e) { (void)e; }];
    }];
}

// Writes the pointer's x and y in points from the primary display's bottom left. Returns 1.
uint32_t browserood_pointer(float *xy, size_t n) {
    if (!xy || n < 2) return 0;
    NSPoint p = NSEvent.mouseLocation;
    xy[0] = (float)p.x;
    xy[1] = (float)p.y;
    return 1;
}

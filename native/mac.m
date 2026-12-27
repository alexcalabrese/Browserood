// What Browserood needs from macOS that Blood's ui doesn't offer: links from other apps, the menu
// bar icon, the default browser and the pointer's place. Everything here runs on the main thread,
// inside ui's event pump, except where noted. src/system.blood declares the same functions.
#import <AppKit/AppKit.h>
#import <ServiceManagement/ServiceManagement.h>

uint32_t browserood_resident(void);

enum { COMMAND_NONE = 0, COMMAND_RESTORE = 1, COMMAND_QUIT = 2, COMMAND_PREFERENCES = 3 };

@interface BrowseroodAgent : NSObject
@end

static BrowseroodAgent *g_agent;
static NSStatusItem *g_item;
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
- (void)preferences:(id)sender { (void)sender; g_command = COMMAND_PREFERENCES; wake(); }
@end

static void add_item(NSMenu *menu, NSString *title, SEL action) {
    [menu addItemWithTitle:title action:action keyEquivalent:@""].target = g_agent;
}

// A curve with one handle at (x, y), as in the logo's outline.
static void curve(NSBezierPath *p, double x, double y, double to_x, double to_y) {
    NSPoint a = p.currentPoint;
    [p curveToPoint:NSMakePoint(to_x, to_y)
        controlPoint1:NSMakePoint(a.x + (x - a.x) * 2 / 3, a.y + (y - a.y) * 2 / 3)
        controlPoint2:NSMakePoint(to_x + (x - to_x) * 2 / 3, to_y + (y - to_y) * 2 / 3)];
}

// The logo in one colour, with the globe cut out. The system colours it to suit the menu bar.
// The outline is the small one in tools/icons.py, on a grid of 100 by 100 that goes down.
static NSImage *bar_icon(void) {
    NSBezierPath *drop = [NSBezierPath bezierPath];
    [drop moveToPoint:NSMakePoint(46.6, 6.6)];
    curve(drop, 50, 2.8, 53.4, 6.6);
    [drop curveToPoint:NSMakePoint(84, 61) controlPoint1:NSMakePoint(62, 16.4) controlPoint2:NSMakePoint(84, 39)];
    [drop appendBezierPathWithArcWithCenter:NSMakePoint(50, 61) radius:34 startAngle:0 endAngle:180];
    [drop curveToPoint:NSMakePoint(46.6, 6.6) controlPoint1:NSMakePoint(16, 39) controlPoint2:NSMakePoint(38, 16.4)];
    [drop closePath];
    NSBezierPath *globe = [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(22.5, 33.5, 55, 55)];
    NSBezierPath *lines = [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(39, 30, 22, 62)];
    [lines moveToPoint:NSMakePoint(21, 61)];
    [lines lineToPoint:NSMakePoint(79, 61)];
    lines.lineWidth = 5;
    NSImage *icon = [NSImage imageWithSize:NSMakeSize(18, 18) flipped:YES drawingHandler:^BOOL(NSRect to) {
        NSAffineTransform *fit = [NSAffineTransform transform];
        [fit scaleBy:to.size.width / 100];
        [fit concat];
        [NSColor.blackColor set];
        [drop fill];
        NSGraphicsContext.currentContext.compositingOperation = NSCompositingOperationDestinationOut;
        [globe fill];
        NSGraphicsContext.currentContext.compositingOperation = NSCompositingOperationSourceOver;
        [globe addClip];
        [lines stroke];
        return YES;
    }];
    icon.template = YES;
    icon.accessibilityDescription = @"Browserood";
    return icon;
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
        add_item(menu, @"Restore recently closed URL", @selector(restore:));
        [menu addItem:NSMenuItem.separatorItem];
        add_item(menu, @"Preferences...", @selector(preferences:));
        [menu addItem:NSMenuItem.separatorItem];
        add_item(menu, @"Quit", @selector(quit:));
        g_item = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
        g_item.button.image = bar_icon();
        g_item.button.toolTip = @"Browserood";
        g_item.menu = menu;
    }
}

// The menu bar icon's menu, for native/mac_updates.m.
NSMenu *browserood_menu(void) { return g_item.menu; }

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

// 1 when this app is the default browser.
uint32_t browserood_is_default(void) {
    @autoreleasepool {
        NSURL *app = [NSWorkspace.sharedWorkspace URLForApplicationToOpenURL:[NSURL URLWithString:@"https://example.com"]];
        NSString *mine = NSBundle.mainBundle.bundleIdentifier;
        return app && mine && [[NSBundle bundleWithURL:app].bundleIdentifier isEqualToString:mine];
    }
}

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

// 1 when macOS starts this app at login.
uint32_t browserood_starts_at_login(void) {
    if (!browserood_resident()) return 0;
    @autoreleasepool { return SMAppService.mainAppService.status == SMAppServiceStatusEnabled; }
}

// Turns starting at login on or off. macOS shows it in System Settings, where the user can refuse.
void browserood_start_at_login(uint32_t on) {
    if (!browserood_resident()) return;
    @autoreleasepool {
        SMAppService *me = SMAppService.mainAppService;
        NSError *error = nil;
        if (!(on ? [me registerAndReturnError:&error] : [me unregisterAndReturnError:&error])) NSLog(@"browserood: start at login: %@", error);
        // Turned off there before, so only the user can turn it on again.
        if (on && me.status == SMAppServiceStatusRequiresApproval) [SMAppService openSystemSettingsLoginItems];
    }
}

// 1 when macOS is set to dark. Automatic counts as what it is now.
uint32_t browserood_is_dark(void) {
    @autoreleasepool {
        NSString *style = [NSUserDefaults.standardUserDefaults persistentDomainForName:NSGlobalDomain][@"AppleInterfaceStyle"];
        return [style isKindOfClass:NSString.class] && [style caseInsensitiveCompare:@"Dark"] == NSOrderedSame;
    }
}

// Writes the pointer's x and y in points from the primary display's bottom left. Returns 1.
uint32_t browserood_pointer(float *xy, size_t n) {
    if (!xy || n < 2) return 0;
    NSPoint p = NSEvent.mouseLocation;
    xy[0] = (float)p.x;
    xy[1] = (float)p.y;
    return 1;
}

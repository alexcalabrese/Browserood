// Updates on macOS, by Sparkle: https://sparkle-project.org. tools/bundle-mac.sh puts it inside the
// app, and it's loaded from there, so a bare binary and the tests do without. Everything here runs on
// the main thread, inside ui's event pump. src/system.blood declares the same functions.
#import <AppKit/AppKit.h>
#include "updates.h"

NSMenu *browserood_menu(void); // native/mac.m

// The few parts of Sparkle used here, as its headers have them.
@protocol BrowseroodUpdater
@property (nonatomic) BOOL automaticallyDownloadsUpdates;
- (void)resetUpdateCycle;
@end
@protocol BrowseroodUpdaterController
- (id)initWithStartingUpdater:(BOOL)start updaterDelegate:(id)delegate userDriverDelegate:(id)driverDelegate;
- (void)checkForUpdates:(id)sender;
@property (nonatomic, readonly) id<BrowseroodUpdater> updater;
@end

@interface BrowseroodUpdates : NSObject
@end

static BrowseroodUpdates *g_updates;
static id<BrowseroodUpdaterController> g_controller;
static NSMenuItem *g_menu_item;
static uint32_t g_state = UPDATES_NONE;

static void now(uint32_t state) {
    g_state = state;
    g_menu_item.title = state == UPDATES_FOUND ? @"Update Browserood..." : @"Check for Updates...";
}

@implementation BrowseroodUpdates
- (void)updater:(id)updater didFindValidUpdate:(id)item { (void)updater; (void)item; now(UPDATES_FOUND); }
- (void)updaterDidNotFindUpdate:(id)updater { (void)updater; now(UPDATES_ON); }
// After "Skip This Version" (0) there's nothing left to offer.
- (void)updater:(id)updater userDidMakeChoice:(NSInteger)choice forUpdate:(id)item state:(id)state {
    (void)updater; (void)item; (void)state;
    if (choice == 0) now(UPDATES_ON);
}
// Sparkle's window can open behind others, because it doesn't take the keyboard from another app. The
// menu and the preferences say that there's an update too.
- (BOOL)supportsGentleScheduledUpdateReminders { return YES; }
- (void)check:(id)sender { [g_controller checkForUpdates:sender]; }
@end

// Starts looking for updates and adds a choice to the menu under "Preferences...", if this app was
// built with Sparkle and knows where to look. Sparkle reads the version from the bundle.
void browserood_updates_start(const uint8_t *version, size_t n) {
    (void)version; (void)n;
    NSMenu *menu = browserood_menu();
    NSBundle *app = NSBundle.mainBundle;
    if (!menu || g_controller || ![app objectForInfoDictionaryKey:@"SUFeedURL"]) return;
    NSBundle *sparkle = [NSBundle bundleWithURL:[app.privateFrameworksURL URLByAppendingPathComponent:@"Sparkle.framework"]];
    NSError *error = nil;
    if (![sparkle loadAndReturnError:&error]) {
        NSLog(@"browserood: updates: %@", error);
        return;
    }
    g_updates = [[BrowseroodUpdates alloc] init];
    id made = [NSClassFromString(@"SPUStandardUpdaterController") alloc];
    g_controller = [(id<BrowseroodUpdaterController>)made initWithStartingUpdater:YES updaterDelegate:g_updates userDriverDelegate:g_updates];
    if (!g_controller) return;
    g_menu_item = [menu insertItemWithTitle:@"" action:@selector(check:) keyEquivalent:@"" atIndex:3];
    g_menu_item.target = g_updates;
    now(UPDATES_ON);
}

uint32_t browserood_updates(void) { return g_state; }

void browserood_update(void) { [g_controller checkForUpdates:nil]; }

void browserood_updates_reset(void) {
    if (!g_controller) return;
    g_controller.updater.automaticallyDownloadsUpdates = NO;
    NSUserDefaults *mine = NSUserDefaults.standardUserDefaults;
    for (NSString *key in @[@"SUSkippedVersion", @"SUSkippedMajorVersion", @"SUSkippedMajorSubreleaseVersion"]) [mine removeObjectForKey:key];
    [g_controller.updater resetUpdateCycle];
}

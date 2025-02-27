//
//  AppDelegate.m
//  OMEGA
//
//  Created by Markus Fritze on 08.02.22.
//

#import "AppDelegate.h"
#import "OmegaTileLibrary.h"
#import "OmegaBattlefield.h"


@interface OmegaBattlefieldView : NSView
@property OmegaBattlefield *battleField;
@property ColorTableTLB colorTable;
@property OmegaTileLibrary *terrainTlb;
@end

@implementation OmegaBattlefieldView
- (void)awakeFromNib
{
    self.battleField = [[OmegaBattlefield alloc] initWithName:@"AUSTIN.FL"];
    OmegaTileLibrary *alwaysTlb = [OmegaTileLibrary tileLibrary:@"ALWAYS.TLB"];
    self.colorTable = [alwaysTlb colorTableForTile:0];
    self.terrainTlb = [OmegaTileLibrary tileLibrary:@"TERRAIN.TLB"];

    [self.window makeFirstResponder:self];
}

//- (void)keyDown:(NSEvent *)event
//{
//    NSString *characters = event.charactersIgnoringModifiers;
//    if(characters.length > 0) {
//        unichar character = [characters characterAtIndex:0];
//        NSLog(@"-keyDown:%c", character);
//        if (character == NSUpArrowFunctionKey) {
//        } else if (character == NSDownArrowFunctionKey) {
//        } else if (character == NSLeftArrowFunctionKey) {
//        } else if (character == NSRightArrowFunctionKey) {
//        }
//    }
//}
//
//- (void)keyUp:(NSEvent *)event
//{
//    NSString *characters = event.characters;
//    if(characters.length > 0) {
//        unichar character = [characters characterAtIndex:0];
//        NSLog(@"-keyUp:%c", character);
//        if (character == NSUpArrowFunctionKey) {
//        } else if (character == NSDownArrowFunctionKey) {
//        } else if (character == NSLeftArrowFunctionKey) {
//        } else if (character == NSRightArrowFunctionKey) {
//        }
//    }
//}

- (void)drawRect:(NSRect)dirtyRect
{
    static NSCache<NSNumber *, NSImage *> *sCache = nil;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        sCache = [[NSCache alloc] init];
    });

    const CGFloat tileSize = 16;
    for (NSUInteger y = 0; y < BATTLEFIELD_HEIGHT; ++y) {
        for (NSUInteger x = 0; x < BATTLEFIELD_WIDTH; ++x) {
            BattlefieldTile tile = [self.battleField getTileAtX:x Y:y];
            NSImage *image = [sCache objectForKey:@(tile)];
            if (!image) {
                image = [self.terrainTlb imageForTile:tile colorTable:self.colorTable];
                if (image)
                    [sCache setObject:image forKey:@(tile)];
            }
            [image drawInRect:NSMakeRect(x * tileSize, (BATTLEFIELD_HEIGHT - 1) * tileSize - y * tileSize, tileSize, tileSize)];
        }
    }
}

@end

#pragma mark -

@interface LogEntry : NSObject
@property (class, readonly) NSString *formatPercent;
@property (class, readonly) NSString *formatOffOn;
@property (class, readonly) NSString *formatDirections;

@property (copy) NSString *variable;
@property (copy) NSNumber *value;
@property (copy) NSString *format;
@property (readonly) NSString *valueString;
+ (instancetype)logEntryVar:(NSString *)var value:(NSNumber *)val;
+ (instancetype)logEntryVar:(NSString *)var value:(NSNumber *)val format:(NSString *)format;
@end
@implementation LogEntry

+ (NSString *)formatPercent
{
    return @"%";
}
+ (NSString *)formatOffOn
{
    return @"0:OFF;1:ON";
}
+ (NSString *)formatDirections
{
    return @"0:Noth;1:Northeast;2:East;3:Southeast;4:South;5:Southwest;6:West;7;Northwest";
}

+ (instancetype)logEntryVar:(NSString *)var value:(NSNumber *)val format:(NSString *)format
{
    LogEntry *entry = [[LogEntry alloc] init];
    entry.variable = var;
    entry.value = val;
    entry.format = format;
    return entry;
}

+ (instancetype)logEntryVar:(NSString *)var value:(NSNumber *)val
{
    return [self logEntryVar:var value:val format:nil];
}

- (NSString *)valueString
{
    if (!self.value)
        return nil;
    NSArray<NSString *> *options = [self.format componentsSeparatedByString:@";"];
    if (options.count > 1) { // enum options
        for (NSString *option in options) {
            NSArray<NSString *> *param = [option componentsSeparatedByString:@":"];
            if (param[0].integerValue == self.value.integerValue)
                return param[1];
        }
    } else if (options.count == 1) { // unit?
        return [NSString stringWithFormat:@"%@%@", self.value, options.firstObject];
    }
    return [NSString stringWithFormat:@"%@", self.value];
}
@end

#pragma mark -

@interface AppDelegate ()
@property IBOutlet NSWindow *battleFieldWindow;
@property IBOutlet NSWindow *logWindow;
@property IBOutlet NSTableView *logTable;
@end

@implementation AppDelegate

static NSMutableArray<LogEntry *> *sArray;

- (void)applicationDidFinishLaunching:(NSNotification *)aNotification
{
    sArray = [NSMutableArray arrayWithObjects:[LogEntry logEntryVar:@"On/Off" value:@1 format:LogEntry.formatOffOn], [LogEntry logEntryVar:@"Direction" value:@2 format:LogEntry.formatDirections], [LogEntry logEntryVar:nil value:nil], [LogEntry logEntryVar:@"FFF" value:@100 format:LogEntry.formatPercent], nil];
    [self.logTable reloadData];
    [self.logWindow orderFront:self];
    [self.battleFieldWindow orderFront:self];
}

#pragma mark NSTableViewDataSource

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView;
{
    return sArray.count;
}

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)tableColumn row:(NSInteger)row
{
    NSUserInterfaceItemIdentifier identifier = tableColumn.identifier;
    NSTableCellView *cellView = [tableView makeViewWithIdentifier:identifier owner:self];
    LogEntry *entry = sArray[row];
    if ([identifier isEqualToString:@"Variable"]) {
        cellView.textField.objectValue = entry.variable;
    } else if ([identifier isEqualToString:@"Value"]) {
        cellView.textField.objectValue = entry.valueString;
    }
    return cellView;
}

@end

//
//  OmegaBattlefield.m
//  OMEGA
//
//  Created by Markus Fritze on 09.02.22.
//

#import "OmegaBattlefield.h"

@interface OmegaBattlefield ()
@property NSMutableData *battleField;
@end

@implementation OmegaBattlefield
- (instancetype)initWithName:(NSString *)name
{
    self = [super init];
    if(self) {
        NSURL *omegaDisk = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"OMEGA.DSK"].URLByStandardizingPath;
        self.battleField = [NSMutableData dataWithContentsOfURL:[omegaDisk URLByAppendingPathComponent:name]];
    }
    return self;
}

- (BattlefieldTile)getTileAtX:(uint8)x Y:(uint8)y
{
    const uint8 *battleField = self.battleField.bytes;
    return battleField[x + y * BATTLEFIELD_WIDTH] & 0x7F;
}
@end

//
//  OmegaTile.h
//  OMEGA
//
//  Created by Markus Fritze on 09.02.22.
//

NS_ASSUME_NONNULL_BEGIN

typedef NSDictionary<NSNumber *,NSNumber *> *ColorTableTLB;

@interface OmegaTileLibrary : NSObject
@property NSArray<NSData *> *tlb;

+ (instancetype)tileLibrary:(NSString *)filename;

- (NSData *)dataForTile:(NSUInteger)tileIndex;
- (NSRect)rectForTile:(NSUInteger)tileIndex;
- (NSImage *)imageForTile:(NSUInteger)tileIndex colorTable:(ColorTableTLB)colorTable;
- (ColorTableTLB)colorTableForTile:(NSUInteger)tileIndex;
@end

NS_ASSUME_NONNULL_END

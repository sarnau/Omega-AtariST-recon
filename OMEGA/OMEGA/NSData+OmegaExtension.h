//
//  NSData+OmegaExtension.h
//  OMEGA
//
//  Created by Markus Fritze on 09.02.22.
//

NS_ASSUME_NONNULL_BEGIN

@interface NSData (OmegaExtensions)
- (uint8)readByte:(NSUInteger)offset;
- (uint16)readMSBWord:(NSUInteger)offset;
- (uint32)readMSBLong:(NSUInteger)offset;
@end

NS_ASSUME_NONNULL_END

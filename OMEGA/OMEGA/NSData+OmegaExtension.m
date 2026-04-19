//
//  NSData+OmegaExtension.m
//  OMEGA
//
//  Created by Markus Fritze on 09.02.22.
//

#import "NSData+OmegaExtension.h"

@implementation NSData (OmegaExtensions)
- (uint8)readByte:(NSUInteger)offset
{
    if (offset >= self.length)
        return 0;
    const uint8 *data = self.bytes;
    return data[offset];
}

- (uint16)readMSBWord:(NSUInteger)offset
{
    if (offset + 1 >= self.length)
        return 0;
    const uint8 *data = self.bytes;
    return (data[offset] << 8) | data[offset+1];
}

- (uint32)readMSBLong:(NSUInteger)offset
{
    if (offset + 3 >= self.length)
        return 0;
    const uint8 *data = self.bytes;
    return (data[offset] << 24) | (data[offset+1] << 16) | (data[offset+2] << 8) | data[offset+3];
}
@end

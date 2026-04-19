//
//  OmegaTile.m
//  OMEGA
//
//  Created by Markus Fritze on 09.02.22.
//

#import "OmegaTileLibrary.h"
#import "NSData+OmegaExtension.h"

typedef NS_ENUM(NSUInteger, OmegaTLBFormat) {
    OmegaTLBFormat_RGB_4P_a = 0,
    OmegaTLBFormat_RGB_4P_b = 1,
    OmegaTLBFormat_RGBA_5P_a = 2,
    OmegaTLBFormat_RGBA_5P_b = 3,
    OmegaTLBFormat_RGB_RLE_a = 6,
    OmegaTLBFormat_RGB_RLE_b = 7,
    OmegaTLBFormat_Multi = 9,
    OmegaTLBFormat_Colortable = 10,
};

static const int TLB_HEADERSIZE = 8;

@implementation OmegaTileLibrary
- (NSData *)dataForTile:(NSUInteger)tileIndex
{
    NSData *tileData = self.tlb[tileIndex];
    return [tileData subdataWithRange:NSMakeRange(TLB_HEADERSIZE, tileData.length - TLB_HEADERSIZE)];
}

- (ColorTableTLB)colorTableForTile:(NSUInteger)tileIndex
{
    NSData *tileData = self.tlb[tileIndex];
    const OmegaTLBFormat format = [tileData readByte:7];
    if (format != OmegaTLBFormat_Colortable)
        return nil;
    NSMutableDictionary *colors = NSMutableDictionary.dictionary;
    for(NSInteger offset=TLB_HEADERSIZE; offset<tileData.length; offset += 4) {
        uint32 col = [tileData readMSBLong:offset];
        colors[@((col >> 24) & 0xF)] = @(col & 0xFFFFFF);
    }
    return colors;
}

- (NSRect)rectForTile:(NSUInteger)tileIndex
{
    NSData *tileData = self.tlb[tileIndex];
    const uint16 heightPixels = [tileData readMSBWord:0];
    const uint8 widthInBytes = [tileData readByte:6];
    const NSUInteger width = widthInBytes * 8;
    const NSUInteger height = heightPixels;
    return NSMakeRect(0, 0, width, height);
}

- (NSImage *)imageForTile:(NSUInteger)tileIndex colorTable:(ColorTableTLB)colorTable
{
    NSData *tileData = self.tlb[tileIndex];
    const uint16 heightPixels = [tileData readMSBWord:0];
//    const sint16 yOffset = [tileData readMSBWord:2];
//    const sint16 xOffset = [tileData readMSBWord:4];
    const uint8 widthInBytes = [tileData readByte:6];
    const OmegaTLBFormat format = [tileData readByte:7];
    const uint8 *imgp = tileData.bytes + TLB_HEADERSIZE;
    const NSUInteger width = widthInBytes * 8;
    const NSUInteger height = heightPixels;
    NSBitmapImageRep *imageRep = nil;
    NSUInteger planeCount = 0;
    uint8 *destImgP = NULL;
//    NSLog(@"%lu %lu", (unsigned long)width,(unsigned long)height);
    switch(format) {
    case OmegaTLBFormat_RGB_4P_a:
    case OmegaTLBFormat_RGB_4P_b:
        imageRep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:width pixelsHigh:height bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSCalibratedRGBColorSpace bitmapFormat:0 bytesPerRow:0 bitsPerPixel:0];
        destImgP = imageRep.bitmapData;
        planeCount = 4;
        for(NSInteger y=0; y<height; ++y) {
//            char line[128];
//            memset(line,0,sizeof(line));
            for(NSInteger x=0; x<width; ++x) {
                NSInteger xm = 1 << (7 - (x & 7));
                NSInteger col = 0;
                for(NSInteger plane=0; plane<planeCount; ++plane) {
                    if (imgp[y * widthInBytes + (x >> 3) + plane * widthInBytes * height] & xm)
                        col |= 1 << plane;
                }
                NSUInteger colBitmask = colorTable[@(col & 0xF)].unsignedIntValue;
                *destImgP++ = colBitmask >> 16;
                *destImgP++ = colBitmask >> 8;
                *destImgP++ = colBitmask;
                *destImgP++ = 0xFF;
//                line[x] = '0' + col;
            }
//            NSLog(@"%2ld : %s", (long)y, line);
        }
        break;
    case OmegaTLBFormat_RGBA_5P_a:
    case OmegaTLBFormat_RGBA_5P_b:
        imageRep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:width pixelsHigh:height bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSCalibratedRGBColorSpace bitmapFormat:0 bytesPerRow:0 bitsPerPixel:0];
        destImgP = imageRep.bitmapData;
        planeCount = 5;
        for(NSInteger y=0; y<height; ++y) {
//            char line[128];
//            memset(line,0,sizeof(line));
            for(NSInteger x=0; x<width; ++x) {
                NSInteger xm = 1 << (7 - (x & 7));
                NSInteger col = 0;
                for(NSInteger plane=0; plane<planeCount; ++plane) {
                    if (imgp[y * widthInBytes + (x >> 3) + plane * widthInBytes * height] & xm)
                        col |= 1 << plane;
                }
                if (col & 1) { // alpha
//                    col = -0x10;
                    *destImgP++ = 0x00;
                    *destImgP++ = 0x00;
                    *destImgP++ = 0x00;
                    *destImgP++ = 0x00;
                } else {
                    NSUInteger colBitmask = colorTable[@(col & 0xF)].unsignedIntValue;
                    *destImgP++ = colBitmask >> 16;
                    *destImgP++ = colBitmask >> 8;
                    *destImgP++ = colBitmask;
                    *destImgP++ = 0xFF;
                }
//                line[x] = '0' + col;
            }
//            NSLog(@"%2ld : %s", (long)y, line);
        }
        break;
    case OmegaTLBFormat_RGB_RLE_a:
        break;
    case OmegaTLBFormat_RGB_RLE_b:
        break;
    case OmegaTLBFormat_Multi:
        break;
    case OmegaTLBFormat_Colortable:
        return nil;
    }
    if(!imageRep.bitmapData) {
        NSLog(@"Format %lu", (unsigned long)format);
        return nil;
    }
    NSImage *img = [[NSImage alloc] init];
    [img addRepresentation:imageRep];
    return img;
}

- (NSString *)description
{
    NSMutableArray *slist = NSMutableArray.array;
    NSUInteger index = 0;
    for(NSData *t in self.tlb) {
        uint16 height = [t readMSBWord:0];
        sint16 yOffset = [t readMSBWord:2];
        sint16 xOffset = [t readMSBWord:4];
        uint8 widthInBytes = [t readByte:6];
        OmegaTLBFormat format = [t readByte:7];
        [slist addObject:[NSString stringWithFormat:@"#%ld Format:%d %dx%d, x:%d,y:%d", index, (int)format, widthInBytes * 8, height, xOffset,yOffset]];
        ++index;
    }
    return [NSString stringWithFormat:@"TLB%@", slist];
}

+ (instancetype)tileLibrary:(NSString *)filename
{
    OmegaTileLibrary *tlb = [[OmegaTileLibrary alloc] init];
    NSURL *omegaDisk = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"OMEGA.DSK"].URLByStandardizingPath;
    NSData *d = [NSData dataWithContentsOfURL:[omegaDisk URLByAppendingPathComponent:filename]];
    const NSUInteger tableStart = 10; // file header
    if (d.length < tableStart)
        return nil;
    char header[5];
    header[4] = 0;
    [d getBytes:header range:NSMakeRange(0, 4)];
    if (strcmp(header, "TLBR"))
        return nil;
    uint32 filesize = [d readMSBLong:4];
    if (filesize != d.length)
        return nil;
    uint16 entryCount = [d readMSBWord:8];
    if (entryCount & 0x8000) {
        entryCount &= 0x7FFF;
        NSLog(@"Huffman encoded data, TABLE.DEC is needed.");
        return nil;
    }
    NSUInteger dataStart = tableStart + (entryCount + 1) * 4;
    NSMutableArray<NSData *> *tlbList = NSMutableArray.array;
    for(NSInteger tlbIndex=0; tlbIndex < entryCount; ++tlbIndex) {
        NSUInteger startOffset = [d readMSBLong:tableStart + tlbIndex * 4];
        NSUInteger endOffset = [d readMSBLong:tableStart + (tlbIndex + 1) * 4];
        [tlbList addObject:[NSData dataWithBytes:d.bytes + dataStart + startOffset length:endOffset-startOffset]];
    }
    tlb.tlb = tlbList;
    return tlb;
}
@end

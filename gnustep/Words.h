/* What Olaireky says, in the person's language (Japanese or English), as
 * the macOS and Qt windows say it. */
#import <AppKit/AppKit.h>

BOOL Japanese(void);
NSString *T(NSString *english, NSString *japanese);

@interface Words : NSObject
+ (NSString *)name:(NSDictionary *)o;
+ (NSString *)place:(NSString *)where;
+ (NSString *)peer:(NSDictionary *)o;
+ (NSString *)portUse:(long long)port proto:(NSString *)proto;
+ (NSString *)bytes:(long long)n;
+ (NSString *)percent:(long long)part of:(long long)whole;
+ (NSArray *)merged:(NSArray *)parts byApp:(BOOL)byApp;
+ (long long)total:(NSDictionary *)o;
+ (long long)num:(id)v;
+ (NSImage *)placeIcon:(NSString *)where;
+ (NSImage *)programIcon:(NSDictionary *)o;
@end

/* The bars' colours: those of the icon (received blue, sent orange). */
NSColor *RxColor(void);
NSColor *TxColor(void);

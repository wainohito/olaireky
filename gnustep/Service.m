#import "Service.h"

#include <gio/gio.h>

static NSString *Json(NSDictionary *o)
{
  NSData *d = [NSJSONSerialization dataWithJSONObject:o options:0 error:NULL];
  return d ? [[NSString alloc] initWithData:d encoding:NSUTF8StringEncoding] : @"{}";
}

@implementation Service {
  __weak id<ServiceClient> client;
  BOOL busy;
}

- (instancetype)initWithClient:(id<ServiceClient>)c
{
  if ((self = [super init]))
    client = c;
  return self;
}

- (BOOL)busy
{
  return busy;
}

/* One call: its answer as a dictionary, or NULL with *problem set. */
static NSDictionary *Call(GDBusConnection *bus, const char *method, NSString *arg, NSString **problem, NSString **detail)
{
  GError *err = NULL;
  GVariant *r = g_dbus_connection_call_sync(bus, "org.whitegate.Daemon1", "/org/whitegate/Daemon1",
                                            "org.whitegate.Daemon1", method,
                                            arg ? g_variant_new("(s)", [arg UTF8String]) : NULL,
                                            G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE, 15000, NULL, &err);
  if (!r) {
    gchar *remote = err ? g_dbus_error_get_remote_error(err) : NULL;
    BOOL gone = !remote || strstr(remote, "ServiceUnknown") || strstr(remote, "NameHasNoOwner") ||
                strstr(remote, "NoReply");
    /* Where Debian's package puts it, and the NextBSD version (its
     * package, or built and installed by hand into /Local). */
    NSFileManager *fm = [NSFileManager defaultManager];
    BOOL installed = [fm fileExistsAtPath:@"/usr/libexec/whitegate/whitegated"] ||
                     [fm fileExistsAtPath:@"/usr/local/libexec/whitegate/whitegated"] ||
                     [fm fileExistsAtPath:@"/Local/Library/WhiteGate/whitegated"];
    *problem = !installed ? @"missing" : gone ? @"stopped" : @"error";
    *detail = err ? [NSString stringWithUTF8String:err->message] : @"";
    g_free(remote);
    g_clear_error(&err);
    return NULL;
  }
  const gchar *s = NULL;
  g_variant_get(r, "(&s)", &s);
  NSData *d = [NSData dataWithBytes:s length:strlen(s)];
  id o = [NSJSONSerialization JSONObjectWithData:d options:0 error:NULL];
  g_variant_unref(r);
  return [o isKindOfClass:[NSDictionary class]] ? o : @{};
}

- (void)fetch:(NSDictionary *)query series:(NSDictionary *)series
{
  if (busy)
    return;
  busy = YES;
  [NSThread detachNewThreadSelector:@selector(run:) toTarget:self withObject:@[ query, series ]];
}

- (void)run:(NSArray *)args
{
  @autoreleasepool {
    NSString *problem = nil, *detail = @"";
    NSMutableDictionary *answer = [NSMutableDictionary dictionary];
    GError *err = NULL;
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &err);
    if (!bus) {
      problem = @"stopped";
      detail = err ? [NSString stringWithUTF8String:err->message] : @"";
      g_clear_error(&err);
    } else {
      NSDictionary *status = Call(bus, "GetStatus", nil, &problem, &detail);
      if (status && ![status[@"features"] containsObject:@"traffic"]) {
        problem = @"old";
        detail = [status[@"version"] description] ?: @"";
        status = nil;
      }
      NSDictionary *totals = status ? Call(bus, "GetTraffic", Json(args[0]), &problem, &detail) : nil;
      if (totals) {
        NSString *ignored = nil, *ignoredDetail = nil;
        /* Without it, the rows still show, without their sparklines. */
        NSDictionary *lines = Call(bus, "GetTrafficSeries", Json(args[1]), &ignored, &ignoredDetail);
        answer[@"status"] = status;
        answer[@"totals"] = totals;
        answer[@"series"] = lines ?: @{};
      }
      g_object_unref(bus);
    }
    if (problem) {
      answer[@"problem"] = problem;
      answer[@"detail"] = detail ?: @"";
    }
    [self performSelectorOnMainThread:@selector(done:) withObject:answer waitUntilDone:NO];
  }
}

- (void)done:(NSDictionary *)answer
{
  busy = NO;
  [client fetched:answer];
}

@end

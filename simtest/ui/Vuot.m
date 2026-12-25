// Vuốt thật trên màn hình iPhone giả lập rồi bấm nút lúc dòng thời gian còn trôi theo đà
#import <XCTest/XCTest.h>
#import <objc/message.h>
@interface NSObject (XCRieng)
- (id)initForTouchAtPoint:(CGPoint)p offset:(double)t;
- (void)moveToPoint:(CGPoint)p atOffset:(double)t;
- (void)liftUpAtOffset:(double)t;
- (id)initWithName:(NSString *)n interfaceOrientation:(long long)o;
- (void)addPointerEventPath:(id)p;
- (BOOL)synthesizeWithError:(NSError **)e;
- (id)eventSynthesizer;
- (id)synthesizeEvent:(id)r completion:(void (^)(BOOL, NSError *))c;
@end

@interface Vuot : XCTestCase
@end
@implementation Vuot
- (id)vuot:(CGPoint)a toi:(CGPoint)b trong:(double)d luc:(double)t0 giu:(double)g {
  id p = [[NSClassFromString(@"XCPointerEventPath") alloc] initForTouchAtPoint:a offset:t0];
  int n = (int)MAX(4, d * 60);
  for (int i = 1; i <= n; i++) [p moveToPoint:CGPointMake(a.x + (b.x - a.x) * i / n, a.y + (b.y - a.y) * i / n) atOffset:t0 + d * i / n];
  if (g > 0) [p moveToPoint:CGPointMake(b.x, b.y + 0.5) atOffset:t0 + d + g];
  [p liftUpAtOffset:t0 + d + g + 0.002];
  return p;
}
- (id)giu:(CGPoint)a toi:(CGPoint)b trong:(double)d {
  id p = [[NSClassFromString(@"XCPointerEventPath") alloc] initForTouchAtPoint:a offset:0];
  [p moveToPoint:CGPointMake(a.x + 0.5, a.y) atOffset:0.65];
  int n = (int)MAX(4, d * 60);
  for (int i = 1; i <= n; i++) [p moveToPoint:CGPointMake(a.x + (b.x - a.x) * i / n, a.y + (b.y - a.y) * i / n) atOffset:0.65 + d * i / n];
  [p moveToPoint:CGPointMake(b.x, b.y + 0.5) atOffset:0.65 + d + 1.4];
  [p liftUpAtOffset:0.65 + d + 1.42];
  return p;
}
- (id)cham:(CGPoint)a luc:(double)t0 {
  id p = [[NSClassFromString(@"XCPointerEventPath") alloc] initForTouchAtPoint:a offset:t0];
  [p liftUpAtOffset:t0 + 0.08];
  return p;
}
- (BOOL)phat:(NSString *)ten cac:(NSArray *)ps {
  id r = [[NSClassFromString(@"XCSynthesizedEventRecord") alloc] initWithName:ten interfaceOrientation:1];
  for (id p in ps) [r addPointerEventPath:p];
  __block NSError *er = nil; __block BOOL ok = NO; NSString *cach = @"khong co cach";
  @try {
    id dev = XCUIDevice.sharedDevice;
    if ([r respondsToSelector:@selector(synthesizeWithError:)]) { cach = @"record"; NSError *e2 = nil; ok = [r synthesizeWithError:&e2]; er = e2; }
    else if ([dev respondsToSelector:@selector(eventSynthesizer)]) {
      cach = @"device"; id sy = [dev eventSynthesizer]; XCTestExpectation *x = [self expectationWithDescription:ten];
      [sy synthesizeEvent:r completion:^(BOOL k, NSError *e) { ok = k; er = e; [x fulfill]; }];
      [self waitForExpectations:@[x] timeout:30];
    }
  } @catch (NSException *ex) { NSLog(@"UIPHA %@ NGOAI LE %@", ten, ex); }
  NSLog(@"UIPHA %@ %@ ok=%d %@", ten, cach, ok, er ?: @"");
  return ok;
}
- (void)testVuot {
  self.continueAfterFailure = YES;
  XCUIApplication *app = [[XCUIApplication alloc] init];
  app.launchEnvironment = @{@"XC_GPT_BASE": @"http://127.0.0.1:8099"};
  [app launch];
  XCUIElement *mk = [app.staticTexts matchingPredicate:[NSPredicate predicateWithFormat:@"label BEGINSWITH 'TOADO'"]].firstMatch;
  XCTAssertTrue([mk waitForExistenceWithTimeout:420]);
  NSLog(@"UIPHA lop %@ %@", NSClassFromString(@"XCPointerEventPath"), NSClassFromString(@"XCSynthesizedEventRecord"));
  for (int ph = 0; ph < 90; ph++) {
    NSArray<NSString *> *q = nil;
    for (int k = 0; k < 900; k++) {
      NSString *l = mk.exists ? mk.label : @""; q = [l componentsSeparatedByString:@" "];
      if (q.count > 9 && [q[1] intValue] == ph) break;
      if ([l hasPrefix:@"TOADO HET"]) { NSLog(@"UIPHA het"); return; }
      q = nil; [NSThread sleepForTimeInterval:0.4];
    }
    if (!q) { NSLog(@"UIPHA %d khong thay toa do: %@", ph, mk.exists ? mk.label : @"-"); return; }
    // TOADO pha kieu tachx tachy xoax xoay playx playy tly
    CGRect f = mk.frame; double oy = 0, ox = 0; NSString *kieu = q[2];
    CGPoint tach = CGPointMake([q[3] doubleValue] + ox, [q[4] doubleValue] + oy), xoa = CGPointMake([q[5] doubleValue] + ox, [q[6] doubleValue] + oy), play = CGPointMake([q[7] doubleValue] + ox, [q[8] doubleValue] + oy);
    double y = [q[9] doubleValue] + oy; CGPoint A = CGPointMake(310, y), B = CGPointMake(110, y), C = CGPointMake(200, y);
    if (ph == 0) NSLog(@"UIPHA man %@ moc %@ tach %@", NSStringFromCGRect(app.frame), NSStringFromCGRect(f), NSStringFromCGPoint(tach));
    // TOADO pha BAM x y | KEO x1 y1 x2 y2 giay | VUOT x1 y1 x2 y2 | CHUM x y rong1 rong2
    if ([kieu isEqualToString:@"BAM"]) [self phat:kieu cac:@[[self cham:tach luc:0]]];
    else if ([kieu isEqualToString:@"BAMNHANH"]) [self phat:kieu cac:@[[self cham:tach luc:0], [self cham:tach luc:0.35], [self cham:tach luc:0.7]]];
    else if ([kieu isEqualToString:@"KEO"]) [self phat:kieu cac:@[[self vuot:tach toi:xoa trong:[q[7] doubleValue] / 1000.0 luc:0 giu:0.3]]];
    else if ([kieu isEqualToString:@"GIU"]) [self phat:kieu cac:@[[self giu:tach toi:xoa trong:[q[7] doubleValue] / 1000.0]]];
    else if ([kieu isEqualToString:@"VUOT"]) [self phat:kieu cac:@[[self vuot:tach toi:xoa trong:0.14 luc:0 giu:0]]];
    else if ([kieu isEqualToString:@"CHUM"]) { double r1 = [q[5] doubleValue] / 2, r2 = [q[6] doubleValue] / 2; [self phat:kieu cac:@[[self vuot:CGPointMake(tach.x - r1, tach.y) toi:CGPointMake(tach.x - r2, tach.y) trong:1.2 luc:0 giu:0.1], [self vuot:CGPointMake(tach.x + r1, tach.y) toi:CGPointMake(tach.x + r2, tach.y) trong:1.2 luc:0 giu:0.1]]]; }
    else if ([kieu isEqualToString:@"TACH1"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:tach luc:0.42]]];
    else if ([kieu isEqualToString:@"TACH2"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:tach luc:0.95]]];
    else if ([kieu isEqualToString:@"TACH3"]) [self phat:kieu cac:@[[self vuot:A toi:C trong:0.16 luc:0 giu:0], [self cham:tach luc:0.30]]];
    else if ([kieu isEqualToString:@"TACH4"]) [self phat:kieu cac:@[[self vuot:B toi:A trong:0.10 luc:0 giu:0], [self cham:tach luc:0.35]]];
    else if ([kieu isEqualToString:@"TACH5"]) [self phat:kieu cac:@[[self cham:tach luc:0]]];
    else if ([kieu isEqualToString:@"XOA"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:xoa luc:0.42]]];
    else if ([kieu isEqualToString:@"PHAT"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:play luc:0.45]]];
    else if ([kieu isEqualToString:@"TROI"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0]]];
    else if ([kieu isEqualToString:@"KEOLAI"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:tach luc:0.42], [self vuot:A toi:C trong:1.0 luc:1.3 giu:0.4]]];
    else if ([kieu isEqualToString:@"HAINGON"]) [self phat:kieu cac:@[[self vuot:A toi:B trong:2.0 luc:0 giu:0.4], [self cham:tach luc:1.0]]];
    else if ([kieu isEqualToString:@"KEORIENG"]) { [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0], [self cham:tach luc:0.42]]]; [NSThread sleepForTimeInterval:0.5]; [self phat:@"KEORIENG2" cac:@[[self vuot:A toi:C trong:1.0 luc:0 giu:0.4]]]; }
    else if ([kieu isEqualToString:@"YENKEO"]) { [self phat:kieu cac:@[[self cham:tach luc:0]]]; [NSThread sleepForTimeInterval:0.5]; [self phat:@"YENKEO2" cac:@[[self vuot:A toi:C trong:1.0 luc:0 giu:0.4]]]; }
    else if ([kieu isEqualToString:@"TROIKEO"]) { [self phat:kieu cac:@[[self vuot:A toi:B trong:0.12 luc:0 giu:0]]]; [NSThread sleepForTimeInterval:0.6]; [self phat:@"TROIKEO2" cac:@[[self vuot:A toi:C trong:1.0 luc:0 giu:0.4]]]; }
    else NSLog(@"UIPHA khong biet %@", kieu);
    [NSThread sleepForTimeInterval:([@[@"BAM", @"BAMNHANH", @"KEO", @"GIU", @"VUOT", @"CHUM"] containsObject:kieu] ? 0.3 : 3)];
  }
}
@end

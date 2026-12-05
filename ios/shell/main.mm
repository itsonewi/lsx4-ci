// SPDX-FileCopyrightText: Copyright 2024-2026 LSX4 Project
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Minimal iOS application shell for LSX4.
//
// It exists so the iOS build path can be verified end to end on macOS: the same
// translation-unit, SDK, deployment target and bundle packaging as the shipped
// runtime, without depending on the closed iOS frontend that is not part of this
// repository. It reports what it was built with so a packaged .ipa can be
// inspected on device.

#import <UIKit/UIKit.h>

#include "LSX4AppleRuntime.h"

#include <cstdio>
#include <string>
#include <sys/utsname.h>

#ifndef LSX4_IOS_BUILD_REVISION
#define LSX4_IOS_BUILD_REVISION "unknown"
#endif
#ifndef LSX4_IOS_MARKETING_VERSION
#define LSX4_IOS_MARKETING_VERSION "0.0"
#endif
#ifndef LSX4_IOS_DEPLOYMENT_TARGET
#define LSX4_IOS_DEPLOYMENT_TARGET "0.0"
#endif

namespace {

std::string BuildReport() {
    std::string report;
    report += "LSX4 for iOS\n";
    report += "version      ";
    report += LSX4_IOS_MARKETING_VERSION;
    report += "\n";

    report += "revision     ";
    report += LSX4_IOS_BUILD_REVISION;
    report += "\n";

    report += "min iOS      ";
    report += LSX4_IOS_DEPLOYMENT_TARGET;
    report += "\n";

    struct utsname info {};
    if (uname(&info) == 0) {
        report += "machine      ";
        report += info.machine;
        report += "\n";
    }

    report += "renderer     ";
#ifdef LSX4_IOS_HAS_CORE
    report += "Funnel ARM core linked";
#else
    report += "shell only (core not linked)";
#endif
    report += "\n";

    char status[512] = {0};
    if (lsx4_apple_runtime_describe(status, sizeof(status)) >= 0) {
        report += "runtime      ";
        report += status;
        report += "\n";
    }

    char probe[512] = {0};
    if (lsx4_apple_ps5_execution_probe(probe, sizeof(probe)) >= 0) {
        report += "probe        ";
        report += probe;
        report += "\n";
    }

    report += "runtime abi  ";
    report += std::to_string(lsx4_apple_runtime_abi_version());
    report += "\n";

    report += "\n";
    report += "This build verifies the iOS toolchain, SDK, runtime ABI and bundle\n"
              "packaging. The Funnel ARM renderer is linked when the workflow is\n"
              "run with the core option enabled.\n";
    return report;
}

} // namespace

@interface LSX4ViewController : UIViewController
@end

@implementation LSX4ViewController {
    UILabel* _label;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithRed:0.055f green:0.067f blue:0.086f alpha:1.0f];

    _label = [[UILabel alloc] initWithFrame:self.view.bounds];
    _label.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _label.numberOfLines = 0;
    _label.textAlignment = NSTextAlignmentLeft;
    _label.textColor = [UIColor colorWithWhite:0.92f alpha:1.0f];
    _label.font = [UIFont monospacedSystemFontOfSize:13.0 weight:UIFontWeightRegular];
    _label.text = [NSString stringWithUTF8String:BuildReport().c_str()];
    _label.translatesAutoresizingMaskIntoConstraints = NO;

    [self.view addSubview:_label];
    [NSLayoutConstraint activateConstraints:@[
        [_label.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor
                                             constant:16.0],
        [_label.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor
                                              constant:-16.0],
        [_label.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor
                                         constant:16.0],
        [_label.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor
                                            constant:-16.0],
    ]];
}

@end

@interface LSX4AppDelegate : UIResponder <UIApplicationDelegate>
@property(strong, nonatomic) UIWindow* window;
@end

@implementation LSX4AppDelegate

- (BOOL)application:(UIApplication*)application
    didFinishLaunchingWithOptions:(NSDictionary*)launchOptions {
    self.window = [[UIWindow alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
    self.window.rootViewController = [[LSX4ViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}

@end

int main(int argc, char* argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([LSX4AppDelegate class]));
    }
}

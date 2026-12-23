#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "EventHubUI.h"

// Windows-ի գրաֆիկական ծրագրի մեկնարկը։
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    // Բացում ենք EventHub-ի ինտերֆեյսը։
    return runEventHub(instance, show);
}

# Third-party notices

The Telink SDK and inherited project files retain their original license headers.

The TCL112AC format and encoder in src/svc/ir_tcl.c are based on protocol definitions and behavior in IRremoteESP8266, ir_Tcl.h and ir_Tcl.cpp.

Copyright 2019, 2021, 2022 David Conran and IRremoteESP8266 contributors.

Upstream: https://github.com/crankyoldgit/IRremoteESP8266
Reference files: https://github.com/crankyoldgit/IRremoteESP8266/blob/master/src/ir_Tcl.h and https://github.com/crankyoldgit/IRremoteESP8266/blob/master/src/ir_Tcl.cpp
Accessed 2026-12-12. The derived TCL encoder is provided under LGPL-2.1-or-later; full terms are in docs/IRremoteESP8266-LICENSE.txt. Source is included so it can be rebuilt and modified. This project uses a portable C encoder and Telink hardware driver rather than the Arduino library runtime.

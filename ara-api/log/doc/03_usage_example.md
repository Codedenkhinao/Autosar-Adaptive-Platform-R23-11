Usage example {#usage_example}
====================================================

The following minimal sample code demonstrates the usage of the implementation of Log and Trace:

```cpp
#include "ara/log/loggger.h"
#include "ara/log/log_stream.h"

using namespace ara::log;

int main(int argc, char **argv) {

/**
 * Configure the logging framework.
 * ************************************************************
 */
ara::core::Initialize();

Logger& context1 = CreateLogger("CTX1", "A sample context", LogLevel::kInfo);

context1.LogInfo()
        << (bool) true
        << (uint16_t) 1000 /* uint8_t, uint_32 and uint_64 defined as well */
        << (int16_t) -1000 /* int8_t, int_32 and int_64 defined as well */
        << (float) -1.2345 /* double defined as well */
        << Arg(0xAB, Hex(2))
        << Arg(0xCD, Bin(8))
        << "TestString"    /* ara::core::StringView defined as well */;

context1.WithLevel(LogLevel::kInfo) << "op<< with programmatic log level:" << 100.7 << 5 << 12 << 4.0;
context1.LogInfo().WithLocation(__FILE__, __LINE__) << "op<< with location:" << 100.7 << 5 << 12 << 4.0;

return 0;
```

In line 8, the underlying logging framework DLT is configured as part of the overall framework initialization. When the application as such is defined, it needs one or more logging contexts. A logging context is defined by a context ID, a context description and a loglevel as depicted in in line 10.

Each log context owns six member functions to log messages, one for each log level: LogFatal(), LogError(), LogWarn(), LogInfo(), LogDebug() and LogVerbose(). They return an object of type LogStream. Its usage is depicted in lines 13-19. There is also, however, a generic WithLevel() member function that takes a log level as argument.

The example above results in console output similar to:

{{

[...] ECU1 TEST CTX1 log info V 7 [1 1000 -1000 -1.2345 0xab 11001101 TestString]

}}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbuiltin-macro-redefined"
#undef __DATE__
#undef __TIME__
#undef __TIMESTAMP__
#pragma clang diagnostic pop
#pragma GCC poison __DATE__ __TIME__ __TIMESTAMP__

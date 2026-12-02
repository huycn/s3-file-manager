# Performance checks (task 11.2). They run with small sizes in the regular test run;
# see each file for the variables that scale them up to the full benchmark.
s3fm_add_test(tst_perf_listing SOURCES tst_perf_listing.cpp PerfUtil.h LABELS perf ui LIBS s3fm_ui)
# Also uploads to the S3 test endpoint when S3FM_TEST_ENDPOINT is set.
s3fm_add_test(tst_perf_transfer SOURCES tst_perf_transfer.cpp PerfUtil.h LABELS perf LIBS s3fm_core)

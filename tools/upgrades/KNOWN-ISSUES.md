# Deferred audio investigation

Linux make test failed in tests/test_spu2_split.cpp at line 219 on commit
860b2b00ae29312c33ae8cadda028f164a39f66c, job 161214262897, run 52136200278.
The reverb work-area voice scenario expected both the inline output and hash to
differ from baseline. At least one comparison failed. Thread and inline paths
reported matching b4fe49e8a4dfecf9 hashes and 192000 frames each for this case.
No audible issue has been established. Reproduce against upstream before
touching mixer code. Compare the inline baseline, reverb voice onset, samples
and state hashes separately. Leave the assertion in place.

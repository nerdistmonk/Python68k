# Runs each Lib/test module in its own import and records the real outcome.
# Output: one line per module in testresults.txt, PASS or FAIL with the exception.
import os
import sys
import string

names = string.split("""test_MimeWriter test_array test_binascii test_builtin test_cmath
test_cpickle test_errno test_exceptions test_grammar test_gzip test_long
test_math test_md5 test_new test_ntpath test_opcodes test_operations
test_operator test_pickle test_pow test_re test_regex test_rfc822 test_rotor
test_sha test_strftime test_strop test_struct test_time test_timing
test_tokenize test_types test_unpack test_userdict test_userlist test_xmllib""")

out = open('Unix:Python152:testresults.txt', 'w')
for name in names:
    outcome = 'PASS'
    # test_tokenize opens its data file relative to the current directory,
    # so it runs from Lib:test:. Other tests need the normal directory.
    here = os.getcwd()
    if name == 'test_tokenize':
        os.chdir('Unix:Python152:Lib:test:')
    try:
        exec 'import test.' + name
    except:
        info = sys.exc_info()
        outcome = 'FAIL %s: %s' % (str(info[0]), str(info[1])[:120])
    os.chdir(here)
    line = '%s %s\n' % (name, outcome)
    out.write(line)
    out.flush()
    print line[:-1]
out.write('DONE\n')
out.close()
print 'ALL DONE'

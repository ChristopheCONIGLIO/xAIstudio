# Embedded JavaScript test engine

Duktape 2.7.0 (MIT), upstream revision 03d4d728f8365021de6955c649e6dcd05dcca99f. The generated distributable was retrieved from deepin-community/duktape at 910fc3e6e3f590b9440c807a686d20b5931102f9 (src-noline). See LICENSE.txt and AUTHORS.rst.

Local configuration changes: interrupt counter and execution deadline callback; regular expression support disabled, with rejecting stubs for the pre-generated built-in table. Developer Lab gives each unit test a fresh heap, an 8 MiB allocation quota, a bounded bytecode execution budget, and no registered host bindings. The Duktape global is removed. This runs ES5.1 functions; it is not a general-purpose application sandbox or a guarantee against engine-level defects.

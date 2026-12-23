# Changes to CPython code (PSF-2.0: a brief summary of the changes made to Python)

src/support/set_hash.hpp contains, translated to C++ from CPython 3.14.10, the hash of a frozenset
(_shuffle_bits and frozenset_hash_impl of Objects/setobject.c), for sets of small integers: matplotlib names the font
subsets of a PDF file after it. The set's hash table is not included: its empty and dummy entries, which
CPython mixes in and takes out again, are never mixed in, and the values are given as a list.
Nothing else of CPython is included.

static const uint16_t presym_length_table[] = {
  1,	/* ! */
  1,	/* % */
  1,	/* & */
  1,	/* * */
  1,	/* + */
  1,	/* - */
  1,	/* / */
  1,	/* < */
  1,	/* > */
  1,	/* ^ */
  1,	/* ` */
  1,	/* a */
  1,	/* e */
  1,	/* h */
  1,	/* i */
  1,	/* k */
  1,	/* p */
  1,	/* r */
  1,	/* s */
  1,	/* v */
  1,	/* x */
  1,	/* y */
  1,	/* | */
  1,	/* ~ */
  2,	/* != */
  2,	/* !~ */
  2,	/* $! */
  2,	/* ** */
  2,	/* +@ */
  2,	/* -@ */
  2,	/* << */
  2,	/* <= */
  2,	/* == */
  2,	/* =~ */
  2,	/* >= */
  2,	/* >> */
  2,	/* GC */
  2,	/* [] */
  2,	/* sv */
  3,	/* <=> */
  3,	/* === */
  3,	/* NAN */
  3,	/* []= */
  3,	/* abs */
  3,	/* ary */
  3,	/* cmp */
  3,	/* div */
  3,	/* dup */
  3,	/* end */
  3,	/* idx */
  3,	/* key */
  3,	/* len */
  3,	/* lim */
  3,	/* map */
  3,	/* max */
  3,	/* mid */
  3,	/* min */
  3,	/* new */
  3,	/* num */
  3,	/* obj */
  3,	/* pop */
  3,	/* pos */
  3,	/* quo */
  3,	/* str */
  3,	/* sub */
  3,	/* sym */
  3,	/* val */
  4,	/* Hash */
  4,	/* NONE */
  4,	/* Proc */
  4,	/* all? */
  4,	/* any? */
  4,	/* args */
  4,	/* attr */
  4,	/* call */
  4,	/* ceil */
  4,	/* chop */
  4,	/* debt */
  4,	/* each */
  4,	/* eql? */
  4,	/* fdiv */
  4,	/* find */
  4,	/* flag */
  4,	/* full */
  4,	/* grep */
  4,	/* gsub */
  4,	/* hash */
  4,	/* join */
  4,	/* key? */
  4,	/* keys */
  4,	/* last */
  4,	/* live */
  4,	/* loop */
  4,	/* map! */
  4,	/* name */
  4,	/* nan? */
  4,	/* next */
  4,	/* nil? */
  4,	/* opts */
  4,	/* plen */
  4,	/* push */
  4,	/* send */
  4,	/* size */
  4,	/* sort */
  4,	/* stat */
  4,	/* step */
  4,	/* sub! */
  4,	/* succ */
  4,	/* to_a */
  4,	/* to_f */
  4,	/* to_i */
  4,	/* to_s */
  4,	/* upto */
  4,	/* vals */
  4,	/* warn */
  5,	/* @args */
  5,	/* @name */
  5,	/* Array */
  5,	/* Class */
  5,	/* Float */
  5,	/* Range */
  5,	/* _keys */
  5,	/* arity */
  5,	/* ary_F */
  5,	/* ary_T */
  5,	/* assoc */
  5,	/* begin */
  5,	/* block */
  5,	/* bytes */
  5,	/* cause */
  5,	/* chomp */
  5,	/* chop! */
  5,	/* class */
  5,	/* clear */
  5,	/* clone */
  5,	/* first */
  5,	/* floor */
  5,	/* found */
  5,	/* gsub! */
  5,	/* index */
  5,	/* is_a? */
  5,	/* merge */
  5,	/* other */
  5,	/* print */
  5,	/* raise */
  5,	/* round */
  5,	/* shift */
  5,	/* slice */
  5,	/* sort! */
  5,	/* split */
  5,	/* start */
  5,	/* state */
  5,	/* store */
  5,	/* times */
  6,	/* Fixnum */
  6,	/* Kernel */
  6,	/* Module */
  6,	/* Object */
  6,	/* String */
  6,	/* Symbol */
  6,	/* __id__ */
  6,	/* chomp! */
  6,	/* concat */
  6,	/* delete */
  6,	/* detect */
  6,	/* divmod */
  6,	/* downto */
  6,	/* empty? */
  6,	/* enable */
  6,	/* equal? */
  6,	/* extend */
  6,	/* freeze */
  6,	/* ifnone */
  6,	/* inject */
  6,	/* intern */
  6,	/* lambda */
  6,	/* length */
  6,	/* offset */
  6,	/* others */
  6,	/* public */
  6,	/* rassoc */
  6,	/* reduce */
  6,	/* rehash */
  6,	/* reject */
  6,	/* result */
  6,	/* rindex */
  6,	/* select */
  6,	/* string */
  6,	/* to_int */
  6,	/* to_str */
  6,	/* to_sym */
  6,	/* upcase */
  6,	/* value? */
  6,	/* values */
  7,	/* Integer */
  7,	/* Numeric */
  7,	/* Warning */
  7,	/* __merge */
  7,	/* collect */
  7,	/* default */
  7,	/* disable */
  7,	/* entries */
  7,	/* finite? */
  7,	/* frozen? */
  7,	/* getbyte */
  7,	/* include */
  7,	/* inspect */
  7,	/* member? */
  7,	/* message */
  7,	/* pattern */
  7,	/* pointer */
  7,	/* prepend */
  7,	/* private */
  7,	/* reject! */
  7,	/* replace */
  7,	/* require */
  7,	/* reverse */
  7,	/* select! */
  7,	/* sep_len */
  7,	/* setbyte */
  7,	/* to_enum */
  7,	/* to_hash */
  7,	/* to_proc */
  7,	/* unshift */
  7,	/* upcase! */
  8,	/* INFINITY */
  8,	/* KeyError */
  8,	/* NilClass */
  8,	/* __delete */
  8,	/* __ensure */
  8,	/* __except */
  8,	/* __send__ */
  8,	/* __svalue */
  8,	/* allocate */
  8,	/* autoload */
  8,	/* between? */
  8,	/* bytesize */
  8,	/* collect! */
  8,	/* default= */
  8,	/* downcase */
  8,	/* each_key */
  8,	/* extended */
  8,	/* find_all */
  8,	/* has_key? */
  8,	/* include? */
  8,	/* included */
  8,	/* kind_of? */
  8,	/* receiver */
  8,	/* reverse! */
  8,	/* self_len */
  8,	/* str_each */
  8,	/* truncate */
  9,	/* @receiver */
  9,	/* Exception */
  9,	/* NameError */
  9,	/* TrueClass */
  9,	/* TypeError */
  9,	/* __compact */
  9,	/* __outer__ */
  9,	/* _sys_fail */
  9,	/* ancestors */
  9,	/* autoload? */
  9,	/* backtrace */
  9,	/* byteindex */
  9,	/* byteslice */
  9,	/* const_get */
  9,	/* const_set */
  9,	/* delete_at */
  9,	/* downcase! */
  9,	/* each_byte */
  9,	/* each_line */
  9,	/* exception */
  9,	/* infinite? */
  9,	/* inherited */
  9,	/* iterator? */
  9,	/* object_id */
  9,	/* partition */
  9,	/* prepended */
  9,	/* protected */
  9,	/* separator */
  10,	/* Comparable */
  10,	/* Enumerable */
  10,	/* FalseClass */
  10,	/* IndexError */
  10,	/* RangeError */
  10,	/* __case_eqq */
  10,	/* __num_to_a */
  10,	/* byterindex */
  10,	/* bytesplice */
  10,	/* capitalize */
  10,	/* class_eval */
  10,	/* deprecated */
  10,	/* each_index */
  10,	/* each_value */
  10,	/* has_value? */
  10,	/* initialize */
  10,	/* step_limit */
  10,	/* step_ratio */
  10,	/* superclass */
  11,	/* BasicObject */
  11,	/* FrozenError */
  11,	/* RUBY_ENGINE */
  11,	/* RegexpError */
  11,	/* ScriptError */
  11,	/* SyntaxError */
  11,	/* __svalue_eq */
  11,	/* attr_reader */
  11,	/* attr_writer */
  11,	/* capitalize! */
  11,	/* const_added */
  11,	/* deconstruct */
  11,	/* module_eval */
  11,	/* respond_to? */
  11,	/* step_limit= */
  11,	/* step_ratio= */
  12,	/* RUBY_VERSION */
  12,	/* RuntimeError */
  12,	/* __ENCODING__ */
  12,	/* __attached__ */
  12,	/* __pat_values */
  12,	/* alias_method */
  12,	/* block_given? */
  12,	/* default_proc */
  12,	/* exclude_end? */
  12,	/* generational */
  12,	/* instance_of? */
  12,	/* method_added */
  12,	/* remove_const */
  12,	/* symbol_count */
  12,	/* undef_method */
  13,	/* ArgumentError */
  13,	/* MRUBY_VERSION */
  13,	/* NoMemoryError */
  13,	/* NoMethodError */
  13,	/* StandardError */
  13,	/* StopIteration */
  13,	/* __backtrace__ */
  13,	/* __classname__ */
  13,	/* __sub_replace */
  13,	/* __update_hash */
  13,	/* attr_accessor */
  13,	/* const_missing */
  13,	/* default_proc= */
  13,	/* define_method */
  13,	/* extend_object */
  13,	/* instance_eval */
  13,	/* set_backtrace */
  14,	/* LocalJumpError */
  14,	/* MRUBY_PLATFORM */
  14,	/* MRUBY_REVISION */
  14,	/* __upto_endless */
  14,	/* const_defined? */
  14,	/* interval_ratio */
  14,	/* method_missing */
  14,	/* method_removed */
  14,	/* paragraph_mode */
  15,	/* MRUBY_COPYRIGHT */
  15,	/* SystemCallError */
  15,	/* __const_flags__ */
  15,	/* __defined_cvar? */
  15,	/* __defined_gvar? */
  15,	/* __defined_ivar? */
  15,	/* append_features */
  15,	/* each_with_index */
  15,	/* initialize_copy */
  15,	/* interval_ratio= */
  15,	/* malloc_increase */
  15,	/* method_defined? */
  15,	/* module_function */
  15,	/* public_constant */
  16,	/* FloatDomainError */
  16,	/* MRUBY_RELEASE_NO */
  16,	/* SystemStackError */
  16,	/* __defined_const? */
  16,	/* __defined_super? */
  16,	/* __defined_yield? */
  16,	/* deconstruct_keys */
  16,	/* malloc_threshold */
  16,	/* method_undefined */
  16,	/* prepend_features */
  16,	/* private_constant */
  17,	/* MRUBY_DESCRIPTION */
  17,	/* ZeroDivisionError */
  17,	/* __defined_method? */
  17,	/* generational_mode */
  17,	/* malloc_threshold= */
  18,	/* MRUBY_RELEASE_DATE */
  18,	/* deprecate_constant */
  18,	/* generational_mode= */
  19,	/* NotImplementedError */
  19,	/* RUBY_ENGINE_VERSION */
  19,	/* __method_recursive? */
  19,	/* compare_by_identity */
  19,	/* public_class_method */
  19,	/* respond_to_missing? */
  20,	/* __defined_method_on? */
  20,	/* compare_by_identity? */
  20,	/* dynamic_symbol_count */
  20,	/* private_class_method */
  21,	/* __coerce_step_counter */
  21,	/* __defined_const_path? */
  22,	/* NoMatchingPatternError */
  22,	/* singleton_method_added */
  24,	/* remove_instance_variable */
  24,	/* singleton_method_removed */
  26,	/* singleton_method_undefined */
  2,	/* pc */
  3,	/* env */
  4,	/* proc */
  4,	/* recv */
  7,	/* Binding */
  7,	/* binding */
  15,	/* local_variables */
  15,	/* source_location */
  16,	/* TOPLEVEL_BINDING */
  18,	/* local_variable_get */
  18,	/* local_variable_set */
  23,	/* local_variable_defined? */
  4,	/* eval */
};

static const char * const presym_name_table[] = {
  "!",
  "%",
  "&",
  "*",
  "+",
  "-",
  "/",
  "<",
  ">",
  "^",
  "`",
  "a",
  "e",
  "h",
  "i",
  "k",
  "p",
  "r",
  "s",
  "v",
  "x",
  "y",
  "|",
  "~",
  "!=",
  "!~",
  "$!",
  "**",
  "+@",
  "-@",
  "<<",
  "<=",
  "==",
  "=~",
  ">=",
  ">>",
  "GC",
  "[]",
  "sv",
  "<=>",
  "===",
  "NAN",
  "[]=",
  "abs",
  "ary",
  "cmp",
  "div",
  "dup",
  "end",
  "idx",
  "key",
  "len",
  "lim",
  "map",
  "max",
  "mid",
  "min",
  "new",
  "num",
  "obj",
  "pop",
  "pos",
  "quo",
  "str",
  "sub",
  "sym",
  "val",
  "Hash",
  "NONE",
  "Proc",
  "all?",
  "any?",
  "args",
  "attr",
  "call",
  "ceil",
  "chop",
  "debt",
  "each",
  "eql?",
  "fdiv",
  "find",
  "flag",
  "full",
  "grep",
  "gsub",
  "hash",
  "join",
  "key?",
  "keys",
  "last",
  "live",
  "loop",
  "map!",
  "name",
  "nan?",
  "next",
  "nil?",
  "opts",
  "plen",
  "push",
  "send",
  "size",
  "sort",
  "stat",
  "step",
  "sub!",
  "succ",
  "to_a",
  "to_f",
  "to_i",
  "to_s",
  "upto",
  "vals",
  "warn",
  "@args",
  "@name",
  "Array",
  "Class",
  "Float",
  "Range",
  "_keys",
  "arity",
  "ary_F",
  "ary_T",
  "assoc",
  "begin",
  "block",
  "bytes",
  "cause",
  "chomp",
  "chop!",
  "class",
  "clear",
  "clone",
  "first",
  "floor",
  "found",
  "gsub!",
  "index",
  "is_a?",
  "merge",
  "other",
  "print",
  "raise",
  "round",
  "shift",
  "slice",
  "sort!",
  "split",
  "start",
  "state",
  "store",
  "times",
  "Fixnum",
  "Kernel",
  "Module",
  "Object",
  "String",
  "Symbol",
  "__id__",
  "chomp!",
  "concat",
  "delete",
  "detect",
  "divmod",
  "downto",
  "empty?",
  "enable",
  "equal?",
  "extend",
  "freeze",
  "ifnone",
  "inject",
  "intern",
  "lambda",
  "length",
  "offset",
  "others",
  "public",
  "rassoc",
  "reduce",
  "rehash",
  "reject",
  "result",
  "rindex",
  "select",
  "string",
  "to_int",
  "to_str",
  "to_sym",
  "upcase",
  "value?",
  "values",
  "Integer",
  "Numeric",
  "Warning",
  "__merge",
  "collect",
  "default",
  "disable",
  "entries",
  "finite?",
  "frozen?",
  "getbyte",
  "include",
  "inspect",
  "member?",
  "message",
  "pattern",
  "pointer",
  "prepend",
  "private",
  "reject!",
  "replace",
  "require",
  "reverse",
  "select!",
  "sep_len",
  "setbyte",
  "to_enum",
  "to_hash",
  "to_proc",
  "unshift",
  "upcase!",
  "INFINITY",
  "KeyError",
  "NilClass",
  "__delete",
  "__ensure",
  "__except",
  "__send__",
  "__svalue",
  "allocate",
  "autoload",
  "between?",
  "bytesize",
  "collect!",
  "default=",
  "downcase",
  "each_key",
  "extended",
  "find_all",
  "has_key?",
  "include?",
  "included",
  "kind_of?",
  "receiver",
  "reverse!",
  "self_len",
  "str_each",
  "truncate",
  "@receiver",
  "Exception",
  "NameError",
  "TrueClass",
  "TypeError",
  "__compact",
  "__outer__",
  "_sys_fail",
  "ancestors",
  "autoload?",
  "backtrace",
  "byteindex",
  "byteslice",
  "const_get",
  "const_set",
  "delete_at",
  "downcase!",
  "each_byte",
  "each_line",
  "exception",
  "infinite?",
  "inherited",
  "iterator?",
  "object_id",
  "partition",
  "prepended",
  "protected",
  "separator",
  "Comparable",
  "Enumerable",
  "FalseClass",
  "IndexError",
  "RangeError",
  "__case_eqq",
  "__num_to_a",
  "byterindex",
  "bytesplice",
  "capitalize",
  "class_eval",
  "deprecated",
  "each_index",
  "each_value",
  "has_value?",
  "initialize",
  "step_limit",
  "step_ratio",
  "superclass",
  "BasicObject",
  "FrozenError",
  "RUBY_ENGINE",
  "RegexpError",
  "ScriptError",
  "SyntaxError",
  "__svalue_eq",
  "attr_reader",
  "attr_writer",
  "capitalize!",
  "const_added",
  "deconstruct",
  "module_eval",
  "respond_to?",
  "step_limit=",
  "step_ratio=",
  "RUBY_VERSION",
  "RuntimeError",
  "__ENCODING__",
  "__attached__",
  "__pat_values",
  "alias_method",
  "block_given?",
  "default_proc",
  "exclude_end?",
  "generational",
  "instance_of?",
  "method_added",
  "remove_const",
  "symbol_count",
  "undef_method",
  "ArgumentError",
  "MRUBY_VERSION",
  "NoMemoryError",
  "NoMethodError",
  "StandardError",
  "StopIteration",
  "__backtrace__",
  "__classname__",
  "__sub_replace",
  "__update_hash",
  "attr_accessor",
  "const_missing",
  "default_proc=",
  "define_method",
  "extend_object",
  "instance_eval",
  "set_backtrace",
  "LocalJumpError",
  "MRUBY_PLATFORM",
  "MRUBY_REVISION",
  "__upto_endless",
  "const_defined?",
  "interval_ratio",
  "method_missing",
  "method_removed",
  "paragraph_mode",
  "MRUBY_COPYRIGHT",
  "SystemCallError",
  "__const_flags__",
  "__defined_cvar?",
  "__defined_gvar?",
  "__defined_ivar?",
  "append_features",
  "each_with_index",
  "initialize_copy",
  "interval_ratio=",
  "malloc_increase",
  "method_defined?",
  "module_function",
  "public_constant",
  "FloatDomainError",
  "MRUBY_RELEASE_NO",
  "SystemStackError",
  "__defined_const?",
  "__defined_super?",
  "__defined_yield?",
  "deconstruct_keys",
  "malloc_threshold",
  "method_undefined",
  "prepend_features",
  "private_constant",
  "MRUBY_DESCRIPTION",
  "ZeroDivisionError",
  "__defined_method?",
  "generational_mode",
  "malloc_threshold=",
  "MRUBY_RELEASE_DATE",
  "deprecate_constant",
  "generational_mode=",
  "NotImplementedError",
  "RUBY_ENGINE_VERSION",
  "__method_recursive?",
  "compare_by_identity",
  "public_class_method",
  "respond_to_missing?",
  "__defined_method_on?",
  "compare_by_identity?",
  "dynamic_symbol_count",
  "private_class_method",
  "__coerce_step_counter",
  "__defined_const_path?",
  "NoMatchingPatternError",
  "singleton_method_added",
  "remove_instance_variable",
  "singleton_method_removed",
  "singleton_method_undefined",
  "pc",
  "env",
  "proc",
  "recv",
  "Binding",
  "binding",
  "local_variables",
  "source_location",
  "TOPLEVEL_BINDING",
  "local_variable_get",
  "local_variable_set",
  "local_variable_defined?",
  "eval",
};

static const uint16_t presym_sorted_table[] = {
  1,	/* ! */
  2,	/* % */
  3,	/* & */
  4,	/* * */
  5,	/* + */
  6,	/* - */
  7,	/* / */
  8,	/* < */
  9,	/* > */
  10,	/* ^ */
  11,	/* ` */
  12,	/* a */
  13,	/* e */
  14,	/* h */
  15,	/* i */
  16,	/* k */
  17,	/* p */
  18,	/* r */
  19,	/* s */
  20,	/* v */
  21,	/* x */
  22,	/* y */
  23,	/* | */
  24,	/* ~ */
  25,	/* != */
  26,	/* !~ */
  27,	/* $! */
  28,	/* ** */
  29,	/* +@ */
  30,	/* -@ */
  31,	/* << */
  32,	/* <= */
  33,	/* == */
  34,	/* =~ */
  35,	/* >= */
  36,	/* >> */
  37,	/* GC */
  38,	/* [] */
  407,	/* pc */
  39,	/* sv */
  40,	/* <=> */
  41,	/* === */
  42,	/* NAN */
  43,	/* []= */
  44,	/* abs */
  45,	/* ary */
  46,	/* cmp */
  47,	/* div */
  48,	/* dup */
  49,	/* end */
  408,	/* env */
  50,	/* idx */
  51,	/* key */
  52,	/* len */
  53,	/* lim */
  54,	/* map */
  55,	/* max */
  56,	/* mid */
  57,	/* min */
  58,	/* new */
  59,	/* num */
  60,	/* obj */
  61,	/* pop */
  62,	/* pos */
  63,	/* quo */
  64,	/* str */
  65,	/* sub */
  66,	/* sym */
  67,	/* val */
  68,	/* Hash */
  69,	/* NONE */
  70,	/* Proc */
  71,	/* all? */
  72,	/* any? */
  73,	/* args */
  74,	/* attr */
  75,	/* call */
  76,	/* ceil */
  77,	/* chop */
  78,	/* debt */
  79,	/* each */
  80,	/* eql? */
  419,	/* eval */
  81,	/* fdiv */
  82,	/* find */
  83,	/* flag */
  84,	/* full */
  85,	/* grep */
  86,	/* gsub */
  87,	/* hash */
  88,	/* join */
  89,	/* key? */
  90,	/* keys */
  91,	/* last */
  92,	/* live */
  93,	/* loop */
  94,	/* map! */
  95,	/* name */
  96,	/* nan? */
  97,	/* next */
  98,	/* nil? */
  99,	/* opts */
  100,	/* plen */
  409,	/* proc */
  101,	/* push */
  410,	/* recv */
  102,	/* send */
  103,	/* size */
  104,	/* sort */
  105,	/* stat */
  106,	/* step */
  107,	/* sub! */
  108,	/* succ */
  109,	/* to_a */
  110,	/* to_f */
  111,	/* to_i */
  112,	/* to_s */
  113,	/* upto */
  114,	/* vals */
  115,	/* warn */
  116,	/* @args */
  117,	/* @name */
  118,	/* Array */
  119,	/* Class */
  120,	/* Float */
  121,	/* Range */
  122,	/* _keys */
  123,	/* arity */
  124,	/* ary_F */
  125,	/* ary_T */
  126,	/* assoc */
  127,	/* begin */
  128,	/* block */
  129,	/* bytes */
  130,	/* cause */
  131,	/* chomp */
  132,	/* chop! */
  133,	/* class */
  134,	/* clear */
  135,	/* clone */
  136,	/* first */
  137,	/* floor */
  138,	/* found */
  139,	/* gsub! */
  140,	/* index */
  141,	/* is_a? */
  142,	/* merge */
  143,	/* other */
  144,	/* print */
  145,	/* raise */
  146,	/* round */
  147,	/* shift */
  148,	/* slice */
  149,	/* sort! */
  150,	/* split */
  151,	/* start */
  152,	/* state */
  153,	/* store */
  154,	/* times */
  155,	/* Fixnum */
  156,	/* Kernel */
  157,	/* Module */
  158,	/* Object */
  159,	/* String */
  160,	/* Symbol */
  161,	/* __id__ */
  162,	/* chomp! */
  163,	/* concat */
  164,	/* delete */
  165,	/* detect */
  166,	/* divmod */
  167,	/* downto */
  168,	/* empty? */
  169,	/* enable */
  170,	/* equal? */
  171,	/* extend */
  172,	/* freeze */
  173,	/* ifnone */
  174,	/* inject */
  175,	/* intern */
  176,	/* lambda */
  177,	/* length */
  178,	/* offset */
  179,	/* others */
  180,	/* public */
  181,	/* rassoc */
  182,	/* reduce */
  183,	/* rehash */
  184,	/* reject */
  185,	/* result */
  186,	/* rindex */
  187,	/* select */
  188,	/* string */
  189,	/* to_int */
  190,	/* to_str */
  191,	/* to_sym */
  192,	/* upcase */
  193,	/* value? */
  194,	/* values */
  411,	/* Binding */
  195,	/* Integer */
  196,	/* Numeric */
  197,	/* Warning */
  198,	/* __merge */
  412,	/* binding */
  199,	/* collect */
  200,	/* default */
  201,	/* disable */
  202,	/* entries */
  203,	/* finite? */
  204,	/* frozen? */
  205,	/* getbyte */
  206,	/* include */
  207,	/* inspect */
  208,	/* member? */
  209,	/* message */
  210,	/* pattern */
  211,	/* pointer */
  212,	/* prepend */
  213,	/* private */
  214,	/* reject! */
  215,	/* replace */
  216,	/* require */
  217,	/* reverse */
  218,	/* select! */
  219,	/* sep_len */
  220,	/* setbyte */
  221,	/* to_enum */
  222,	/* to_hash */
  223,	/* to_proc */
  224,	/* unshift */
  225,	/* upcase! */
  226,	/* INFINITY */
  227,	/* KeyError */
  228,	/* NilClass */
  229,	/* __delete */
  230,	/* __ensure */
  231,	/* __except */
  232,	/* __send__ */
  233,	/* __svalue */
  234,	/* allocate */
  235,	/* autoload */
  236,	/* between? */
  237,	/* bytesize */
  238,	/* collect! */
  239,	/* default= */
  240,	/* downcase */
  241,	/* each_key */
  242,	/* extended */
  243,	/* find_all */
  244,	/* has_key? */
  245,	/* include? */
  246,	/* included */
  247,	/* kind_of? */
  248,	/* receiver */
  249,	/* reverse! */
  250,	/* self_len */
  251,	/* str_each */
  252,	/* truncate */
  253,	/* @receiver */
  254,	/* Exception */
  255,	/* NameError */
  256,	/* TrueClass */
  257,	/* TypeError */
  258,	/* __compact */
  259,	/* __outer__ */
  260,	/* _sys_fail */
  261,	/* ancestors */
  262,	/* autoload? */
  263,	/* backtrace */
  264,	/* byteindex */
  265,	/* byteslice */
  266,	/* const_get */
  267,	/* const_set */
  268,	/* delete_at */
  269,	/* downcase! */
  270,	/* each_byte */
  271,	/* each_line */
  272,	/* exception */
  273,	/* infinite? */
  274,	/* inherited */
  275,	/* iterator? */
  276,	/* object_id */
  277,	/* partition */
  278,	/* prepended */
  279,	/* protected */
  280,	/* separator */
  281,	/* Comparable */
  282,	/* Enumerable */
  283,	/* FalseClass */
  284,	/* IndexError */
  285,	/* RangeError */
  286,	/* __case_eqq */
  287,	/* __num_to_a */
  288,	/* byterindex */
  289,	/* bytesplice */
  290,	/* capitalize */
  291,	/* class_eval */
  292,	/* deprecated */
  293,	/* each_index */
  294,	/* each_value */
  295,	/* has_value? */
  296,	/* initialize */
  297,	/* step_limit */
  298,	/* step_ratio */
  299,	/* superclass */
  300,	/* BasicObject */
  301,	/* FrozenError */
  302,	/* RUBY_ENGINE */
  303,	/* RegexpError */
  304,	/* ScriptError */
  305,	/* SyntaxError */
  306,	/* __svalue_eq */
  307,	/* attr_reader */
  308,	/* attr_writer */
  309,	/* capitalize! */
  310,	/* const_added */
  311,	/* deconstruct */
  312,	/* module_eval */
  313,	/* respond_to? */
  314,	/* step_limit= */
  315,	/* step_ratio= */
  316,	/* RUBY_VERSION */
  317,	/* RuntimeError */
  318,	/* __ENCODING__ */
  319,	/* __attached__ */
  320,	/* __pat_values */
  321,	/* alias_method */
  322,	/* block_given? */
  323,	/* default_proc */
  324,	/* exclude_end? */
  325,	/* generational */
  326,	/* instance_of? */
  327,	/* method_added */
  328,	/* remove_const */
  329,	/* symbol_count */
  330,	/* undef_method */
  331,	/* ArgumentError */
  332,	/* MRUBY_VERSION */
  333,	/* NoMemoryError */
  334,	/* NoMethodError */
  335,	/* StandardError */
  336,	/* StopIteration */
  337,	/* __backtrace__ */
  338,	/* __classname__ */
  339,	/* __sub_replace */
  340,	/* __update_hash */
  341,	/* attr_accessor */
  342,	/* const_missing */
  343,	/* default_proc= */
  344,	/* define_method */
  345,	/* extend_object */
  346,	/* instance_eval */
  347,	/* set_backtrace */
  348,	/* LocalJumpError */
  349,	/* MRUBY_PLATFORM */
  350,	/* MRUBY_REVISION */
  351,	/* __upto_endless */
  352,	/* const_defined? */
  353,	/* interval_ratio */
  354,	/* method_missing */
  355,	/* method_removed */
  356,	/* paragraph_mode */
  357,	/* MRUBY_COPYRIGHT */
  358,	/* SystemCallError */
  359,	/* __const_flags__ */
  360,	/* __defined_cvar? */
  361,	/* __defined_gvar? */
  362,	/* __defined_ivar? */
  363,	/* append_features */
  364,	/* each_with_index */
  365,	/* initialize_copy */
  366,	/* interval_ratio= */
  413,	/* local_variables */
  367,	/* malloc_increase */
  368,	/* method_defined? */
  369,	/* module_function */
  370,	/* public_constant */
  414,	/* source_location */
  371,	/* FloatDomainError */
  372,	/* MRUBY_RELEASE_NO */
  373,	/* SystemStackError */
  415,	/* TOPLEVEL_BINDING */
  374,	/* __defined_const? */
  375,	/* __defined_super? */
  376,	/* __defined_yield? */
  377,	/* deconstruct_keys */
  378,	/* malloc_threshold */
  379,	/* method_undefined */
  380,	/* prepend_features */
  381,	/* private_constant */
  382,	/* MRUBY_DESCRIPTION */
  383,	/* ZeroDivisionError */
  384,	/* __defined_method? */
  385,	/* generational_mode */
  386,	/* malloc_threshold= */
  387,	/* MRUBY_RELEASE_DATE */
  388,	/* deprecate_constant */
  389,	/* generational_mode= */
  416,	/* local_variable_get */
  417,	/* local_variable_set */
  390,	/* NotImplementedError */
  391,	/* RUBY_ENGINE_VERSION */
  392,	/* __method_recursive? */
  393,	/* compare_by_identity */
  394,	/* public_class_method */
  395,	/* respond_to_missing? */
  396,	/* __defined_method_on? */
  397,	/* compare_by_identity? */
  398,	/* dynamic_symbol_count */
  399,	/* private_class_method */
  400,	/* __coerce_step_counter */
  401,	/* __defined_const_path? */
  402,	/* NoMatchingPatternError */
  403,	/* singleton_method_added */
  418,	/* local_variable_defined? */
  404,	/* remove_instance_variable */
  405,	/* singleton_method_removed */
  406,	/* singleton_method_undefined */
};

#define MRB_PRESYM_MAX 419

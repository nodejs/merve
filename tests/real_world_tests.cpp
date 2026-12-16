#include "merve.h"
#include "gtest/gtest.h"

TEST(real_world_tests, esbuild_hint_style) {
  auto result = lexer::parse_commonjs("0 && (module.exports = {a, b, c}) && __exportStar(require('fs'));");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 3);
  ASSERT_EQ(result->re_exports.size(), 1);
  SUCCEED();
}

TEST(real_world_tests, getter_opt_outs) {
  auto result = lexer::parse_commonjs("\
    Object.defineProperty(exports, 'a', {\
      enumerable: true,\
      get: function () {\
        return q.p;\
      }\
    });\
  \
    if (false) {\
      Object.defineProperty(exports, 'a', {\
        enumerable: false,\
        get: function () {\
          return dynamic();\
        }\
      });\
    }\
  \
  ");
  ASSERT_TRUE(result.has_value());
  // The lexer doesn't evaluate conditionals like if(false), so the first
  // Object.defineProperty with enumerable:true is detected as an export
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  SUCCEED();
}

TEST(real_world_tests, typescript_reexports) {
  auto result = lexer::parse_commonjs("\
    \"use strict\";\
    function __export(m) {\
        for (var p in m) if (!exports.hasOwnProperty(p)) exports[p] = m[p];\
    }\
    Object.defineProperty(exports, \"__esModule\", { value: true });\
    __export(require(\"external1\"));\
    tslib.__export(require(\"external2\"));\
    __exportStar(require(\"external3\"));\
    tslib1.__exportStar(require(\"external4\"));\
\
    \"use strict\";\
    Object.defineProperty(exports, \"__esModule\", { value: true });\
    var color_factory_1 = require(\"./color-factory\");\
    Object.defineProperty(exports, \"colorFactory\", { enumerable: true, get: function () { return color_factory_1.colorFactory; }, });\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "__esModule");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "colorFactory");
  ASSERT_EQ(result->re_exports.size(), 4);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "external1");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[1]), "external2");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[2]), "external3");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[3]), "external4");
  SUCCEED();
}

TEST(real_world_tests, rollup_babel_reexport_getter) {
  auto result = lexer::parse_commonjs("\
    Object.defineProperty(exports, 'a', {\
      enumerable: true,\
      get: function () {\
        return q.p;\
      }\
    });\
\
    Object.defineProperty(exports, 'b', {\
      enumerable: false,\
      get: function () {\
        return q.p;\
      }\
    });\
\
    Object.defineProperty(exports, \"c\", {\
      get: function get () {\
        return q['p' ];\
      }\
    });\
\
    Object.defineProperty(exports, 'd', {\
      get: function () {\
        return __ns.val;\
      }\
    });\
\
    Object.defineProperty(exports, 'e', {\
      get () {\
        return external;\
      }\
    });\
\
    Object.defineProperty(exports, \"f\", {\
      get: functionget () {\
        return q['p' ];\
      }\
    });\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 4);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "c");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "d");
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "e");
  SUCCEED();
}

TEST(real_world_tests, rollup_babel_reexports) {
  auto result = lexer::parse_commonjs("\
    \"use strict\";\
\
    exports.__esModule = true;\
\
    not.detect = require(\"ignored\");\
\
    var _external = require(\"external\");\
\n\
    // Babel <7.12.0, loose mode\n\
    Object.keys(_external).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      exports[key] = _external[key];\
    });\
\
    var _external2 = require(\"external2\");\
\n\
    // Babel <7.12.0\n\
    Object.keys(_external2).forEach(function (key) {\
      if (key === \"default\" || /*comment!*/ key === \"__esModule\") return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get: function () {\
          return _external2[key];\
        }\
      });\
    });\
\
    var _external001 = require(\"external001\");\
\n\
    // Babel >=7.12.0, loose mode\n\
    Object.keys(_external001).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (key in exports && exports[key] === _external001[key]) return;\
      exports[key] = _external001[key];\
    });\
\
    var _external003 = require(\"external003\");\
\n\
    // Babel >=7.12.0, loose mode, reexports conflicts filter\n\
    Object.keys(_external003).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (Object.prototype.hasOwnProperty.call(_exportNames, key)) return;\
      if (key in exports && exports[key] === _external003[key]) return;\
      exports[key] = _external003[key];\
    });\
\
    var _external002 = require(\"external002\");\
\n\
    // Babel >=7.12.0\n\
    Object.keys(_external002).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (key in exports && exports[key] === _external002[key]) return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get: function () {\
          return _external002[key];\
        }\
      });\
    });\
\
    var _external004 = require(\"external004\");\
\n\
    // Babel >=7.12.0, reexports conflict filter\n\
    Object.keys(_external004).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (Object.prototype.hasOwnProperty.call(_exportNames, key)) return;\
      if (key in exports && exports[key] === _external004[key]) return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get: function () {\
          return _external004[key];\
        }\
      });\
    });\
\
    let external3 = require('external3');\
    const external4 = require('external4');\
\
    Object.keys(external3).forEach(function (k) {\
      if (k !== 'default') Object.defineProperty(exports, k, {\
        enumerable: true,\
        get: function () {\
          return external3[k];\
        }\
      });\
    });\
    Object.keys(external4).forEach(function (k) {\
      if (k !== 'default') exports[k] = external4[k];\
    });\
\
    const externalǽ = require('external😃');\
    Object.keys(externalǽ).forEach(function (k) {\
      if (k !== 'default') exports[k] = externalǽ[k];\
    });\
\
    let external5 = require('e5');\
    let external6 = require('e6');\
    Object.keys(external5).forEach(function (k) {\
      if (k !== 'default' && !Object.hasOwnProperty.call(exports, k)) exports[k] = external5[k];\
    });\
\
    const not = require('not');\
    Object.keys(not).forEach(function (k) {\
      if (k !== 'default' && !a().hasOwnProperty(k)) exports[k] = not[k];\
    });\
\
    Object.keys(external6).forEach(function (k) {\
      if (k !== 'default' && !exports.hasOwnProperty(k)) exports[k] = external6[k];\
    });\
\
    const external𤭢 = require('external𤭢');\
    Object.keys(external𤭢).forEach(function (k) {\
      if (k !== 'default') exports[k] = external𤭢[k];\
    });\
\
    const notexternal1 = require('notexternal1');\
    Object.keys(notexternal1);\
\
    const notexternal2 = require('notexternal2');\
    Object.keys(notexternal2).each(function(){\
    });\
\
    const notexternal3 = require('notexternal3');\
    Object.keys(notexternal2).forEach(function () {\
    });\
\
    const notexternal4 = require('notexternal4');\
    Object.keys(notexternal2).forEach(function (x) {\
    });\
\
    const notexternal5 = require('notexternal5');\
    Object.keys(notexternal5).forEach(function (x) {\
      if (true);\
    });\
\
    const notexternal6 = require('notexternal6');\
    Object.keys(notexternal6).forEach(function (x) {\
      if (x);\
    });\
\
    const notexternal7 = require('notexternal7');\
    Object.keys(notexternal7).forEach(function(x){\
      if (x ==='default');\
    });\
\
    const notexternal8 = require('notexternal8');\
    Object.keys(notexternal8).forEach(function(x){\
      if (x ==='default'||y);\
    });\
\
    const notexternal9 = require('notexternal9');\
    Object.keys(notexternal9).forEach(function(x){\
      if (x ==='default'||x==='__esM');\
    });\
\
    const notexternal10 = require('notexternal10');\
    Object.keys(notexternal10).forEach(function(x){\
      if (x !=='default') return\
    });\
\
    const notexternal11 = require('notexternal11');\
    Object.keys(notexternal11).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
    });\
\
    const notexternal12 = require('notexternal12');\
    Object.keys(notexternal12).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
      export[y] = notexternal12[y];\
    });\
\
    const notexternal13 = require('notexternal13');\
    Object.keys(notexternal13).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
      exports[y] = notexternal13[y];\
    });\
\
    const notexternal14 = require('notexternal14');\
    Object.keys(notexternal14).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
      Object.defineProperty(exports, k, {\
        enumerable: false,\
        get: function () {\
          return external14[k];\
        }\
      });\
    });\
\
    const notexternal15 = require('notexternal15');\
    Object.keys(notexternal15).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
      Object.defineProperty(exports, k, {\
        enumerable: false,\
        get: function () {\
          return externalnone[k];\
        }\
      });\
    });\
\
    const notexternal16 = require('notexternal16');\
    Object.keys(notexternal16).forEach(function(x){\
      if (x ==='default'||x==='__esModule') return\
      exports[x] = notexternal16[x];\
      extra;\
    });\
\
    {\
      const notexternal17 = require('notexternal17');\
      Object.keys(notexternal17).forEach(function(x){\
        if (x ==='default'||x==='__esModule') return\
        exports[x] = notexternal17[x];\
      });\
    }\
\
    var _styles = require(\"./styles\");\
    Object.keys(_styles).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (Object.prototype.hasOwnProperty.call(_exportNames, key)) return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get: function get() {\
          return _styles[key];\
        }\
      });\
    });\
\
    var _styles2 = require(\"./styles2\");\
    Object.keys(_styles2).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (Object.prototype.hasOwnProperty.call(_exportNames, key)) return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get () {\
          return _styles2[key];\
        }\
      });\
    });\
\
    var _Accordion = _interopRequireWildcard(require(\"./Accordion\"));\
    Object.keys(_Accordion).forEach(function (key) {\
      if (key === \"default\" || key === \"__esModule\") return;\
      if (Object.prototype.hasOwnProperty.call(_exportNames, key)) return;\
      Object.defineProperty(exports, key, {\
        enumerable: true,\
        get: function () {\
          return _Accordion[key];\
        }\
      });\
    });\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "__esModule");
  ASSERT_EQ(result->re_exports.size(), 15);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "external");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[1]), "external2");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[2]), "external001");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[3]), "external003");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[4]), "external002");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[5]), "external004");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[6]), "external3");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[7]), "external4");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[8]), "external😃");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[9]), "e5");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[10]), "e6");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[11]), "external𤭢");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[12]), "./styles");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[13]), "./styles2");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[14]), "./Accordion");
  SUCCEED();
}

TEST(real_world_tests, module_exports_reexport_spread) {
  auto result = lexer::parse_commonjs("\
    module.exports = {\
      ...a,\
      ...b,\
      ...require('dep1'),\
      c: d,\
      ...require('dep2'),\
      name\
    };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "c");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "name");
  ASSERT_EQ(result->re_exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "dep1");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[1]), "dep2");
  SUCCEED();
}

TEST(real_world_tests, regexp_case) {
  auto result = lexer::parse_commonjs("\
      class Number {\
\
      }\
      \
      /(\"|')(?<value>(\\\\(\\1)|[^\\1])*)?(\\1)/.exec(`'\\\\\"\\\\'aa'`);\
      \
      const x = `\"${label.replace(/\"/g, \"\\\\\\\"\")}\"`\
  ");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, regexp_division) {
  auto result = lexer::parse_commonjs("\nconst x = num / /'/.exec(l)[0].slice(1, -1)//'\"");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, multiline_string_escapes) {
  auto result = lexer::parse_commonjs("const str = 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAB4AAAAeCAYAAAA7MK6iAAAABmJLR0QA/wAAAAAzJ3zzAAAGTElEQV\\\r\n\t\tRIx+VXe1BU1xn/zjn7ugvL4sIuQnll5U0ELAQxig7WiQYz6NRHa6O206qdSXXSxs60dTK200zNY9q0dcRpMs1jkrRNWmaijCVoaU';\r\n");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, dotted_number) {
  auto result = lexer::parse_commonjs("\
    const x = 5. / 10;\
  ");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, division_operator_case) {
  auto result = lexer::parse_commonjs("\
    function log(r){\
      if(g>=0){u[g++]=m;g>=n.logSz&&(g=0)}else{u.push(m);u.length>=n.logSz&&(g=0)}/^(DBG|TICK): /.test(r)||t.Ticker.tick(454,o.slice(0,200));\
    }\
    \
    (function(n){\
    })();\
  ");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, single_parse_cases) {
  {
    auto result = lexer::parse_commonjs("\'asdf'");
    ASSERT_TRUE(result.has_value());
  }
  {
    auto result = lexer::parse_commonjs("/asdf/");
    ASSERT_TRUE(result.has_value());
  }
  {
    auto result = lexer::parse_commonjs("`asdf`");
    ASSERT_TRUE(result.has_value());
  }
  {
    auto result = lexer::parse_commonjs("/**/");
    ASSERT_TRUE(result.has_value());
  }
  {
    auto result = lexer::parse_commonjs("//");
    ASSERT_TRUE(result.has_value());
  }
  SUCCEED();
}

TEST(real_world_tests, shebang) {
  {
    auto result = lexer::parse_commonjs("#!");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 0);
  }
  {
    auto result = lexer::parse_commonjs("#! (  {\n      exports.asdf = 'asdf';\n    ");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 1);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "asdf");
  }
  SUCCEED();
}

TEST(real_world_tests, module_exports) {\
  auto result = lexer::parse_commonjs("\
    module.exports.asdf = 'asdf';\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "asdf");
  SUCCEED();
}

TEST(real_world_tests, non_identifiers) {\
  auto result = lexer::parse_commonjs("\
    module.exports = { 'ab cd': foo };\
    exports['not identifier'] = 'asdf';\
    exports['\\u{D83C}\\u{DF10}'] = 1;\
    exports['\\u{D83C}'] = 1;\
    exports['\\''] = 1;\
    exports['@notidentifier'] = 'asdf';\
    Object.defineProperty(exports, \"%notidentifier\", { value: x });\
    Object.defineProperty(exports, 'hm🤔', { value: x });\
    exports['⨉'] = 45;\
    exports['α'] = 54;\
    exports.package = 'STRICT RESERVED!';\
    exports.var = 'RESERVED';\
  ");
  ASSERT_TRUE(result.has_value());
  // Note: \u{D83C} alone is a lone high surrogate, which is invalid and skipped
  // But \u{D83C}\u{DF10} together form a valid surrogate pair for U+1F310 (🌐)
  ASSERT_EQ(result->exports.size(), 11);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "ab cd");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "not identifier");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "🌐");  // \u{D83C}\u{DF10} -> U+1F310
  // exports[3] would be \u{D83C} but it's skipped (lone surrogate)
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "'");   // \\' -> '
  ASSERT_EQ(lexer::get_string_view(result->exports[4]), "@notidentifier");
  ASSERT_EQ(lexer::get_string_view(result->exports[5]), "%notidentifier");
  ASSERT_EQ(lexer::get_string_view(result->exports[6]), "hm🤔");
  ASSERT_EQ(lexer::get_string_view(result->exports[7]), "⨉");
  ASSERT_EQ(lexer::get_string_view(result->exports[8]), "α");
  ASSERT_EQ(lexer::get_string_view(result->exports[9]), "package");
  ASSERT_EQ(lexer::get_string_view(result->exports[10]), "var");
  SUCCEED();
}

TEST(real_world_tests, literal_exports) {
  auto result = lexer::parse_commonjs("\
    module.exports = { a, b: c, d, 'e': f };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 4);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "d");
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "e");
  SUCCEED();
}

TEST(real_world_tests, literal_exports_unsupported) {
  // 'a = 5' is invalid object-literal syntax so it is skipped, while the
  // subsequent valid shorthand property 'b' is still detected.
  auto result = lexer::parse_commonjs("\
    module.exports = { a = 5, b };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "b");
  SUCCEED();
}

TEST(real_world_tests, literal_exports_example) {
  auto result = lexer::parse_commonjs("\n\
    module.exports = {\n\
      a: a,\n\
      b: b,\n\
      e: require('d'),\n\
      f: 'f'\n\
    }\n\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 4);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "e");
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "f");
  ASSERT_EQ(result->re_exports.size(), 0);
  SUCCEED();
}

TEST(real_world_tests, literal_exports_complex) {
  auto result = lexer::parse_commonjs("\n\
    function defineProp(name, value) {\n\
      delete module.exports[name];\n\
      module.exports[name] = value;\n\
      return value;\n\
    }\n\
\n\
    module.exports = {\n\
      Parser: Parser,\n\
      Tokenizer: require(\"./Tokenizer.js\"),\n\
      ElementType: require(\"domelementtype\"),\n\
      DomHandler: DomHandler,\n\
      get FeedHandler() {\n\
          return defineProp(\"FeedHandler\", require(\"./FeedHandler.js\"));\n\
      },\n\
      get Stream() {\n\
          return defineProp(\"Stream\", require(\"./Stream.js\"));\n\
      },\n\
      get WritableStream() {\n\
          return defineProp(\"WritableStream\", require(\"./WritableStream.js\"));\n\
      },\n\
      get ProxyHandler() {\n\
          return defineProp(\"ProxyHandler\", require(\"./ProxyHandler.js\"));\n\
      },\n\
      get DomUtils() {\n\
          return defineProp(\"DomUtils\", require(\"domutils\"));\n\
      },\n\
      get CollectingHandler() {\n\
          return defineProp(\n\
              \"CollectingHandler\",\n\
              require(\"./CollectingHandler.js\")\n\
          );\n\
      },\n\
      // For legacy support\n\
      DefaultHandler: DomHandler,\n\
      get RssHandler() {\n\
          return defineProp(\"RssHandler\", this.FeedHandler);\n\
      },\n\
      //helper methods\n\
      parseDOM: function(data, options) {\n\
          var handler = new DomHandler(options);\n\
          new Parser(handler, options).end(data);\n\
          return handler.dom;\n\
      },\n\
      parseFeed: function(feed, options) {\n\
          var handler = new module.exports.FeedHandler(options);\n\
          new Parser(handler, options).end(feed);\n\
          return handler.dom;\n\
      },\n\
      createDomStream: function(cb, options, elementCb) {\n\
          var handler = new DomHandler(cb, options, elementCb);\n\
          return new Parser(handler, options);\n\
      },\n\
      // List of all events that the parser emits\n\
      EVENTS: {\n\
          /* Format: eventname: number of arguments */\n\
          attribute: 2,\n\
          cdatastart: 0,\n\
          cdataend: 0,\n\
          text: 1,\n\
          processinginstruction: 2,\n\
          comment: 1,\n\
          commentend: 0,\n\
          closetag: 1,\n\
          opentag: 2,\n\
          opentagname: 1,\n\
          error: 1,\n\
          end: 0\n\
      }\n\
    };\n\
  ");
  ASSERT_TRUE(result.has_value());
  // Non-accessor properties are detected; getters (FeedHandler, Stream, etc.)
  // and nested EVENTS properties are skipped.
  ASSERT_EQ(result->exports.size(), 9);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "Parser");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "Tokenizer");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "ElementType");
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "DomHandler");
  ASSERT_EQ(lexer::get_string_view(result->exports[4]), "DefaultHandler");
  ASSERT_EQ(lexer::get_string_view(result->exports[5]), "parseDOM");
  ASSERT_EQ(lexer::get_string_view(result->exports[6]), "parseFeed");
  ASSERT_EQ(lexer::get_string_view(result->exports[7]), "createDomStream");
  ASSERT_EQ(lexer::get_string_view(result->exports[8]), "EVENTS");
  ASSERT_EQ(result->re_exports.size(), 0);
  SUCCEED();
}

TEST(real_world_tests, define_property_value) {
  auto result = lexer::parse_commonjs("\
    Object.defineProperty(exports, 'namedExport', { enumerable: false, value: true });\
    Object.defineProperty(exports, 'namedExport', { configurable: false, value: true });\
\
    Object.defineProperty(exports, 'a', {\
      enumerable: false,\
      get () {\
        return p;\
      }\
    });\
    Object.defineProperty(exports, 'b', {\
      configurable: true,\
      get () {\
        return p;\
      }\
    });\
    Object.defineProperty(exports, 'c', {\
      get: () => p\
    });\
    Object.defineProperty(exports, 'd', {\
      enumerable: true,\
      get: function () {\
        return dynamic();\
      }\
    });\
    Object.defineProperty(exports, 'e', {\
      enumerable: true,\
      get () {\
        return 'str';\
      }\
    });\
\
    Object.defineProperty(module.exports, 'thing', { value: true });\
    Object.defineProperty(exports, \"other\", { enumerable: true, value: true });\
    Object.defineProperty(exports, \"__esModule\", { value: true });\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 3);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "thing");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "other");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "__esModule");
  SUCCEED();
}

TEST(real_world_tests, module_assign) {
  auto result = lexer::parse_commonjs("\
    module.exports.asdf = 'asdf';\
    exports = 'asdf';\
    module.exports = require('./asdf');\
    if (maybe)\
      module.exports = require(\"./another\");\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "asdf");
  ASSERT_EQ(result->re_exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "./another");
  SUCCEED();
}

TEST(real_world_tests, simple_export_with_unicode_conversions) {
  auto source = "export var p𓀀s,q";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
  SUCCEED();
}

TEST(real_world_tests, simple_import) {
  auto source = "\
    import test from \"test\";\
    console.log(test);\
  ";

  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT);
  SUCCEED();
}

TEST(real_world_tests, exported_function) {
  auto source = "\
    export function a𓀀 () {\
\
    }\
    export class Q{\
\
    }\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
  SUCCEED();
}

TEST(real_world_tests, export_destructuring) {
  auto source = "\
    export const { a, b } = foo;\
\
    export { ok };\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
  SUCCEED();
}

TEST(real_world_tests, minified_import_syntax) {
  auto source = "import{TemplateResult as t}from\"lit-html\";import{a as e}from\"./chunk-4be41b30.js\";export{j as SVGTemplateResult,i as TemplateResult,g as html,h as svg}from\"./chunk-4be41b30.js\";window.JSCompiler_renameProperty='asdf';";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT);
  SUCCEED();
}

TEST(real_world_tests, plus_plus_division) {
  auto result = lexer::parse_commonjs("\
    tick++/fetti;f=(1)+\")\";\
  ");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, return_bracket_division) {
  auto source = "function variance(){return s/(a-1)}";
  auto result = lexer::parse_commonjs(source);
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, import_meta) {
  auto source = "\
    export var hello = 'world';\
    console.log(import.meta.url);\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
  SUCCEED();
}

TEST(real_world_tests, import_meta_edge_cases) {
  auto source = R"(    // Import meta
    import.
      meta
    // Not import meta
    a.
    import.
      meta
)";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT_META);
  SUCCEED();
}

TEST(real_world_tests, dynamic_import_method) {
  auto source = "\
    class A {\
      import() {\
      }\
    }\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, comments) {
  auto source = "/*\
    VERSION\
  */import util from 'util';\
\
//\
function x() {\
}\
\
      /**/\
      // '\
      /* / */\
      /*\
\
         * export { b }\
      \\*/export { a }\
\
      function () {\
        /***/\
      }\
    ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT);
  SUCCEED();
}

TEST(real_world_tests, bracket_matching) {
  auto result = lexer::parse_commonjs("\
    instance.extend('parseExprAtom', function (nextMethod) {\
      return function () {\
        function parseExprAtom(refDestructuringErrors) {\
          if (this.type === tt._import) {\
            return parseDynamicImport.call(this);\
          }\
          return c(refDestructuringErrors);\
        }\
      }();\
    });\
  ");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, division_regex_ambiguity) {
  auto source = "\
    /as)df/; x();\
    a / 2; '  /  '\
    while (true)\
      /test'/\
    x-/a'/g\
    try {}\
    finally{}/a'/g\
    (x);{f()}/d'export { b }/g\
    ;{}/e'/g;\
    {}/f'/g\
    a / 'b' / c;\
    /a'/ - /b'/;\
    +{} /g -'/g'\
    ('a')/h -'/g'\
    if //x\
    ('a')/i'/g;\
    /asdf/ / /as'df/; // '\
    p = `${/test/ + 5}`;\
    /regex/ / x;\
    function m() {\
      return /*asdf8*// 5/;\
    }\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, template_string_expression_ambiguity) {
  auto source = "\
    `$`\
    import('a');\
    ``\
    exports.a = 'a';\
    `a$b`\
    exports['b'] = 'b';\
    `{$}`\
    exports['b'].b;\
  ";
  auto result = lexer::parse_commonjs(source);
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  SUCCEED();
}

TEST(real_world_tests, export_star_failure) {
  // This should not crash - __exportStar with non-require argument
  auto result = lexer::parse_commonjs("__exportStar((0));");
  ASSERT_TRUE(result.has_value());
  SUCCEED();
}

TEST(real_world_tests, esm_syntax_error_import) {
  auto result = lexer::parse_commonjs("\n        import 'x';\n      ");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT);
}

TEST(real_world_tests, esm_syntax_error_export) {
  auto result = lexer::parse_commonjs("\n        export { x };\n      ");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
}

TEST(real_world_tests, esm_syntax_error_export_function) {
  auto result = lexer::parse_commonjs("\n        syntax?error;\n\n        export function x () {\n\n        }\n      ");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_EXPORT);
}

TEST(real_world_tests, esm_syntax_error_import_meta) {
  auto result = lexer::parse_commonjs("\n        import.meta.url\n      ");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT_META);
}

TEST(real_world_tests, eof_unterminated_brace_error) {
  auto result = lexer::parse_commonjs("(function test() {");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNTERMINATED_BRACE);
}

TEST(real_world_tests, eof_unterminated_paren_error) {
  auto result = lexer::parse_commonjs("(a + b");
  ASSERT_FALSE(result.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNTERMINATED_PAREN);
}

TEST(real_world_tests, error_location_state_resets_after_success) {
  auto failed = lexer::parse_commonjs("\n  import 'x';");
  ASSERT_FALSE(failed.has_value());

  auto loc_after_error = lexer::get_last_error_location();
  ASSERT_TRUE(loc_after_error.has_value());
  ASSERT_EQ(loc_after_error->line, 2u);
  ASSERT_EQ(loc_after_error->column, 3u);

  auto ok = lexer::parse_commonjs("exports.ok = 1;");
  ASSERT_TRUE(ok.has_value());
  ASSERT_FALSE(lexer::get_last_error_location().has_value());
}

TEST(real_world_tests, error_location_crlf_line_counting) {
  auto failed = lexer::parse_commonjs("\r\n  import 'x';");
  ASSERT_FALSE(failed.has_value());
  auto err = lexer::get_last_error();
  ASSERT_TRUE(err.has_value());
  ASSERT_EQ(err, lexer::lexer_error::UNEXPECTED_ESM_IMPORT);

  auto loc = lexer::get_last_error_location();
  ASSERT_TRUE(loc.has_value());
  ASSERT_EQ(loc->line, 2u);
  ASSERT_EQ(loc->column, 3u);
}

TEST(real_world_tests, error_location_import_meta_and_eof) {
  auto import_meta = lexer::parse_commonjs("\n  import.meta.url");
  ASSERT_FALSE(import_meta.has_value());
  ASSERT_EQ(lexer::get_last_error(),
            lexer::lexer_error::UNEXPECTED_ESM_IMPORT_META);

  auto import_meta_loc = lexer::get_last_error_location();
  ASSERT_TRUE(import_meta_loc.has_value());
  ASSERT_EQ(import_meta_loc->line, 2u);
  ASSERT_EQ(import_meta_loc->column, 3u);

  auto eof_unterminated = lexer::parse_commonjs("(a + b");
  ASSERT_FALSE(eof_unterminated.has_value());
  ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::UNTERMINATED_PAREN);

  auto eof_loc = lexer::get_last_error_location();
  ASSERT_TRUE(eof_loc.has_value());
  ASSERT_EQ(eof_loc->line, 1u);
  ASSERT_EQ(eof_loc->column, 7u);
}

TEST(real_world_tests, unicode_escape_sequences) {
  // Test various unicode escape sequences in exports
  auto result = lexer::parse_commonjs("\
    exports['\\u58b8'] = 1;\
    exports['\\n'] = 1;\
    exports['\\xFF'] = 1;\
    exports['\\011'] = 1;\
    exports['\\3z'] = 1;\
  ");
  ASSERT_TRUE(result.has_value());
  // The lexer preserves escape sequences as-is
  ASSERT_EQ(result->exports.size(), 5);
  SUCCEED();
}

TEST(real_world_tests, empty_source) {
  auto result = lexer::parse_commonjs("");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 0);
  ASSERT_EQ(result->re_exports.size(), 0);
  SUCCEED();
}

TEST(real_world_tests, whitespace_only) {
  auto result = lexer::parse_commonjs("   \n\t\r\n   ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 0);
  ASSERT_EQ(result->re_exports.size(), 0);
  SUCCEED();
}

TEST(real_world_tests, nested_require) {
  auto result = lexer::parse_commonjs("\
    const a = require('a');\
    const b = require('b').default;\
    const { c } = require('c');\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 0);
  ASSERT_EQ(result->re_exports.size(), 0);
  SUCCEED();
}

TEST(real_world_tests, conditional_exports) {
  auto result = lexer::parse_commonjs("\
    if (condition) {\
      exports.a = 1;\
    } else {\
      exports.b = 2;\
    }\
  ");
  ASSERT_TRUE(result.has_value());
  // Both exports should be detected
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  SUCCEED();
}

TEST(real_world_tests, exports_in_function) {
  auto result = lexer::parse_commonjs("\
    function setup() {\
      exports.internal = 1;\
    }\
    exports.external = 2;\
  ");
  ASSERT_TRUE(result.has_value());
  // Both exports should be detected (lexer doesn't track scope)
  ASSERT_EQ(result->exports.size(), 2);
  SUCCEED();
}

TEST(real_world_tests, multiple_module_exports_assign) {
  auto result = lexer::parse_commonjs("\
    module.exports = { a: 1 };\
    module.exports = { b: 2 };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  SUCCEED();
}

TEST(real_world_tests, string_with_keywords) {
  // Strings containing keywords should not trigger ESM detection
  auto result = lexer::parse_commonjs("\
    const str1 = 'import x from y';\
    const str2 = \"export default foo\";\
    const str3 = `import.meta.url`;\
    exports.a = 1;\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  SUCCEED();
}

TEST(real_world_tests, comment_with_keywords) {
  // Comments containing keywords should not trigger ESM detection
  auto result = lexer::parse_commonjs("\
    // import x from y\n\
    /* export default foo */\
    exports.a = 1;\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  SUCCEED();
}

TEST(real_world_tests, complex_object_literal) {
  auto result = lexer::parse_commonjs("\
    module.exports = {\
      foo: 'bar',\
      baz: function() {},\
      qux: () => {},\
      nested: { a: 1 }\
    };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 4);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "foo");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "baz");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "qux");
  ASSERT_EQ(lexer::get_string_view(result->exports[3]), "nested");
  SUCCEED();
}

TEST(real_world_tests, prototype_exports) {
  auto result = lexer::parse_commonjs("\
    function MyClass() {}\
    MyClass.prototype.method = function() {};\
    module.exports = MyClass;\
  ");
  ASSERT_TRUE(result.has_value());
  // No named exports, just the default
  SUCCEED();
}

TEST(real_world_tests, exports_shorthand_syntax) {
  auto result = lexer::parse_commonjs("\
    const a = 1, b = 2, c = 3;\
    module.exports = { a, b, c };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 3);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  ASSERT_EQ(lexer::get_string_view(result->exports[2]), "c");
  SUCCEED();
}

TEST(real_world_tests, exports_shorthand_syntax_get) {
  auto result = lexer::parse_commonjs("\
    const get = 1, set = 2;\
    module.exports = { get, set };\
  ");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "get");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "set");
  SUCCEED();
}

TEST(real_world_tests, line_numbers_lf) {
  auto result = lexer::parse_commonjs(
    "// line 1\n"
    "exports.a = 1;\n"
    "\n"
    "exports.b = 2;\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  ASSERT_EQ(result->exports[0].line, 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "b");
  ASSERT_EQ(result->exports[1].line, 4);
}

TEST(real_world_tests, line_numbers_crlf) {
  auto result = lexer::parse_commonjs(
    "// line 1\r\n"
    "exports.x = 1;\r\n"
    "\r\n"
    "exports.y = 2;\r\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "x");
  ASSERT_EQ(result->exports[0].line, 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "y");
  ASSERT_EQ(result->exports[1].line, 4);
}

TEST(real_world_tests, line_numbers_lfcr) {
  auto result = lexer::parse_commonjs(
    "// line 1\n\r"
    "exports.z = 1;\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "z");
  ASSERT_EQ(result->exports[0].line, 3);
}

TEST(real_world_tests, line_numbers_cr) {
  auto result = lexer::parse_commonjs(
    "// line 1\r"
    "exports.w = 1;\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "w");
  ASSERT_EQ(result->exports[0].line, 2);
}

TEST(real_world_tests, line_numbers_reexports) {
  auto result = lexer::parse_commonjs(
    "// line 1\n"
    "module.exports = require('dep1');\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->re_exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "dep1");
  ASSERT_EQ(result->re_exports[0].line, 2);
}

// Regression test for nodejs/node#62212:
// SIGSEGV when parsing a CJS bundle that starts with require() at position 0.
// tryBacktrackAddStarExportBinding was passed (source - 1) and dereferenced
// the pointer before checking it against the source boundary.
TEST(real_world_tests, require_at_start_of_input) {
  // Minimal case: require() as the very first token triggers
  // tryBacktrackAddStarExportBinding(startPos - 1) where startPos == source.
  auto result = lexer::parse_commonjs("require('./foo')");
  ASSERT_TRUE(result.has_value());

  // Typical ncc/webpack bundle pattern that starts with require()
  auto result2 = lexer::parse_commonjs(
    "require('./sourcemap-register.js');"
    "(()=>{var __webpack_modules__={"
    "0:(module,exports,__webpack_require__)=>{"
    "\"use strict\";"
    "var _a=__webpack_require__(1);"
    "exports.default=_a;"
    "}"
    "};"
    "var __webpack_module_cache__={};"
    "function __webpack_require__(id){"
    "var c=__webpack_module_cache__[id];"
    "if(c!==undefined)return c.exports;"
    "var m=__webpack_module_cache__[id]={exports:{}};"
    "__webpack_modules__[id](m,m.exports,__webpack_require__);"
    "return m.exports;}"
    "var __webpack_exports__=__webpack_require__(0);"
    "module.exports=__webpack_exports__;"
    "})();"
  );
  ASSERT_TRUE(result2.has_value());
}

// Matches lexer::STACK_DEPTH in src/parser.cpp.
constexpr size_t kOpenTokenStackDepth = 2048;

TEST(real_world_tests, open_token_stack_depth_still_parses) {
  std::string source(kOpenTokenStackDepth, '(');
  source.append(kOpenTokenStackDepth, ')');
  source += "exports.depth = 1;";
  auto result = lexer::parse_commonjs(source);
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "depth");
}

TEST(real_world_tests, open_token_overflow) {
  std::string source(kOpenTokenStackDepth * 4, '(');
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::OPEN_TOKEN_OVERFLOW);
}

TEST(real_world_tests, open_token_overflow_inside_template) {
  std::string source(kOpenTokenStackDepth, '(');
  source += "`${";
  auto result = lexer::parse_commonjs(source);
  ASSERT_FALSE(result.has_value());
  ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::OPEN_TOKEN_OVERFLOW);
}

TEST(real_world_tests, line_numbers_after_block_comment) {
  auto result = lexer::parse_commonjs(
    "/*\n"
    " * multi-line\n"
    " * comment\n"
    " */\n"
    "exports.after_comment = 1;\n"
  );
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 1);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "after_comment");
  ASSERT_EQ(result->exports[0].line, 5);
}

TEST(real_world_tests, literal_exports_property_assignments) {
  // Exact reproduction from issue #27
  {
    auto result = lexer::parse_commonjs(
      "module.exports= {\n"
      "  test: 5\n"
      "}\n"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 1);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "test");
    ASSERT_EQ(result->exports[0].line, 2u);
  }
  // No whitespace around '=' or '{'
  {
    auto result = lexer::parse_commonjs("module.exports={test:5,'str-key':'v',\"dbl\":true}");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 3);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "test");
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "str-key");
    ASSERT_EQ(lexer::get_string_view(result->exports[2]), "dbl");
  }
  // Multi-line assignment and comments preserve accurate 1-based line numbers
  {
    auto result = lexer::parse_commonjs(
      "// line 1\n"
      "module.exports\n"
      "  =\n"
      "  {\n"
      "    // line 5\n"
      "    first: 1,\n"
      "    second\n"
      "      /* comment */\n"
      "      : 'two',\n"
      "    third: {\n"
      "      nested: 3\n"
      "    },\n"
      "    fourth: 4\n"
      "  };\n"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 4);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "first");
    ASSERT_EQ(result->exports[0].line, 6u);
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "second");
    ASSERT_EQ(result->exports[1].line, 7u);
    ASSERT_EQ(lexer::get_string_view(result->exports[2]), "third");
    ASSERT_EQ(result->exports[2].line, 10u);
    ASSERT_EQ(lexer::get_string_view(result->exports[3]), "fourth");
    ASSERT_EQ(result->exports[3].line, 13u);
  }
}

TEST(real_world_tests, literal_exports_arbitrary_value_expressions) {
  auto result = lexer::parse_commonjs(R"(
    module.exports = {
      num: 5,
      neg: -1.5,
      str: 'a, b, }',
      req: require('dep'),
      member: utility.member,
      bracket: utility['member'],
      ternary: condition ? first(1, 2) : second(3, 4),
      commaExpr: (first(), second()),
      tmpl: `value, ${`${1, 2}`}`,
      regex: /[,}]/g.test(value),
      div: (numerator / denominator) / 2,
      fn: function (a, b) { return { nested: true, other: 2 }; },
      arrow: (x, y) => ({ inner: 1, another: 2 }),
      cls: class { #value = 1; get value() { return this.#value; } },
      arr: [1, 2, { nested: [3, 4] }],
      commented: /* comma, brace } */ 1,
    };
  )");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->re_exports.size(), 0);
  const std::vector<std::string_view> expected = {
    "num", "neg", "str", "req", "member", "bracket", "ternary", "commaExpr",
    "tmpl", "regex", "div", "fn", "arrow", "cls", "arr", "commented"
  };
  ASSERT_EQ(result->exports.size(), expected.size());
  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(lexer::get_string_view(result->exports[i]), expected[i]);
  }
}

TEST(real_world_tests, literal_exports_methods_and_computed_keys) {
  auto result = lexer::parse_commonjs(R"(
    module.exports = {
      method(a, b) { return /[,}]/.test('}'); },
      async task() { return await work(); },
      *sequence() { yield 1; },
      async *stream() { yield await work(); },
      ['computed']: 1,
      ["computedMethod"]() {},
      async ['asyncComputed']() {},
      *['genComputed']() {},
      async *['asyncGenComputed']() {},
      'quotedMethod'() {},
      [dynamic]: 1,
      [getName(1, 2)]: 2,
      ['a' + 'b']: 3,
      0: 'zero',
      async get() {},
      *set() {},
      shorthand,
    };
  )");
  ASSERT_TRUE(result.has_value());
  const std::vector<std::string_view> expected = {
    "method", "task", "sequence", "stream", "computed", "computedMethod",
    "asyncComputed", "genComputed", "asyncGenComputed", "quotedMethod",
    "get", "set", "shorthand"
  };
  ASSERT_EQ(result->exports.size(), expected.size());
  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(lexer::get_string_view(result->exports[i]), expected[i]);
  }
}

TEST(real_world_tests, literal_exports_contextual_keywords_and_accessors) {
  // get, set, async as ordinary property/method/shorthand names are exported.
  {
    auto result = lexer::parse_commonjs(
      "module.exports = { get: 1, set: 2, async: 3 };"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 3);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "get");
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "set");
    ASSERT_EQ(lexer::get_string_view(result->exports[2]), "async");
  }
  {
    auto result = lexer::parse_commonjs(
      "module.exports = { get() { return 1; }, set(v) {}, async() {}, ['get']: 4 };"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 3);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "get");
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "set");
    ASSERT_EQ(lexer::get_string_view(result->exports[2]), "async");
  }
  // Accessors (get/set) are skipped without exporting, and subsequent exports
  // are still detected.
  {
    auto result = lexer::parse_commonjs(R"(
      module.exports = {
        before: 1,
        get lazy() { return sideEffect(); },
        set lazy(v) { sideEffect(v); },
        get 'quoted'() { return 1; },
        get ['computed']() { return 2; },
        set ['computed'](v) {},
        after: 2
      };
    )");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 2);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "before");
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "after");
  }
}

TEST(real_world_tests, literal_exports_spread_and_require_values) {
  auto result = lexer::parse_commonjs(R"(
    module.exports = {
      first: 1,
      ...require('one'),
      ... require('two'),
      ...require('sub').nested,
      ...otherObj,
      second: require('value'),
    };
  )");
  ASSERT_TRUE(result.has_value());
  ASSERT_EQ(result->exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->exports[0]), "first");
  ASSERT_EQ(lexer::get_string_view(result->exports[1]), "second");
  ASSERT_EQ(result->re_exports.size(), 2);
  ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "one");
  ASSERT_EQ(lexer::get_string_view(result->re_exports[1]), "two");
}

TEST(real_world_tests, literal_exports_edge_cases) {
  // Empty object literal
  {
    auto result = lexer::parse_commonjs("module.exports = {};");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 0);
  }
  // Reassigning bare 'exports' does not export object literal properties
  {
    auto result = lexer::parse_commonjs("exports = { test: 5 };");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 0);
  }
  // Comparison '===' / '==' does not match assignment or clear re_exports
  {
    auto result = lexer::parse_commonjs(
      "module.exports = require('./dep');\n"
      "if (module.exports === { fake: 1 }) {}\n"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 0);
    ASSERT_EQ(result->re_exports.size(), 1);
    ASSERT_EQ(lexer::get_string_view(result->re_exports[0]), "./dep");
  }
  // Template literal after an export object must not read stale stack state
  {
    auto result = lexer::parse_commonjs(
      "module.exports = { a: 1 };\n"
      "const s = `${x, y}`;\n"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 1);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "a");
  }
  // Nested module.exports = { ... } inside a method
  {
    auto result = lexer::parse_commonjs(
      "module.exports = {\n"
      "  init() {\n"
      "    module.exports = { inner: 1, inner2: 2 };\n"
      "  },\n"
      "  outer: 3\n"
      "};\n"
    );
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 4);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "init");
    ASSERT_EQ(lexer::get_string_view(result->exports[1]), "inner");
    ASSERT_EQ(lexer::get_string_view(result->exports[2]), "inner2");
    ASSERT_EQ(lexer::get_string_view(result->exports[3]), "outer");
  }
  // Invalid string shorthand without ':' or '(' is not exported
  {
    auto result = lexer::parse_commonjs("module.exports = { 'not-shorthand', valid: 1 };");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->exports.size(), 1);
    ASSERT_EQ(lexer::get_string_view(result->exports[0]), "valid");
  }
  // Unterminated string key inside export object reports syntax error
  {
    auto result = lexer::parse_commonjs("module.exports = { 'unterminated");
    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::UNTERMINATED_STRING_LITERAL);
  }
  // Unterminated export object reports UNTERMINATED_BRACE
  {
    auto result = lexer::parse_commonjs("module.exports = { test: 5");
    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::UNTERMINATED_BRACE);
  }
  // Deeply nested brackets inside export object trigger OPEN_TOKEN_OVERFLOW
  {
    std::string source = "module.exports = { a: ";
    source.append(kOpenTokenStackDepth * 2, '[');
    auto result = lexer::parse_commonjs(source);
    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(lexer::get_last_error(), lexer::lexer_error::OPEN_TOKEN_OVERFLOW);
  }
}

; Runnable file header: shows Run/Debug menu beside the first statement/token in every .zvk file
(
  (source_file . (_) @run)
  (#set! tag "zevqir-run")
)

; Runnable test functions: shows Run button beside each fn test_*()
(
  (fn_decl
    name: (identifier) @run)
  (#match? @run "^test_")
  (#set! tag "zevqir-test")
)

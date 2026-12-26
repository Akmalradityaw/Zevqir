; Mask string literals passed to env_get or assigned to likely secret variables
((call_expr
  function: (identifier) @_fn
  arguments: (arg_list (string) @redact))
  (#eq? @_fn "env_get"))

((var_decl
  name: (identifier) @_name
  value: (string) @redact)
  (#match? @_name "(?i)(secret|token|password|passwd|api_key|apikey)"))

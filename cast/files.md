## files

```
@brief Product asset file names — pane split/join corner-menu icons, the plugin offload stamp, and the plugin file extensions.

Each constant is the literal name of an embedded SVG resource, of the offload
stamp in the plugins folder, of the settings file, or of a file extension.
```

+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| name                         | format  | value                            | format    | description                                          |
+==============================+=========+==================================+===========+======================================================+
| split vertical normal        | toCamel | split_vertical_normal.svg        | toLiteral | Split-vertical corner-menu icon.                     |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| split horizontal normal      | toCamel | split_horizontal_normal.svg      | toLiteral | Split-horizontal corner-menu icon.                   |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| join cells vertical normal   | toCamel | join_cells_vertical_normal.svg   | toLiteral | Join-cells-vertical corner-menu icon.                |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| join cells horizontal normal | toCamel | join_cells_horizontal_normal.svg | toLiteral | Join-cells-horizontal corner-menu icon.              |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| plugins stamp                | toCamel | .plugins-stamp                   | toLiteral | Hash stamp of the plugin archives last offloaded.    |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| archive extension            | toCamel | zip                              | toLiteral | Extension of the plugin archives in the binary data. |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| audio unit extension         | toCamel | component                        | toLiteral | Extension of an Audio Unit bundle.                   |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| settings file name           | toCamel | END.settings                     | toLiteral | Window state file of END in the config directory.    |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+
| theme style sheet            | toCamel | style.css                        | toLiteral | Shipped theme stylesheet resource name.              |
+------------------------------+---------+----------------------------------+-----------+------------------------------------------------------+

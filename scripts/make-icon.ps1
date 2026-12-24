$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Split-Path -Parent $PSScriptRoot
$icons=Join-Path $root 'apps/desktop/src-tauri/icons'
$bitmap=[Drawing.Bitmap]::new(256,256)
$graphics=[Drawing.Graphics]::FromImage($bitmap)
$graphics.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias
$graphics.Clear([Drawing.ColorTranslator]::FromHtml('#302c39'))
$pen=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml('#f9f2ec'),18)
$path=[Drawing.Drawing2D.GraphicsPath]::new()
$path.AddLine(65,194,65,62);$path.AddLine(65,62,126,62);$path.AddBezier(126,62,204,62,210,152,132,158);$path.AddLine(132,158,65,158)
$graphics.DrawPath($pen,$path);$graphics.DrawLine($pen,132,158,192,200)
$accent=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml('#df9b7b'),12)
$graphics.DrawLines($accent,[Drawing.Point[]]@([Drawing.Point]::new(71,116),[Drawing.Point]::new(107,176),[Drawing.Point]::new(161,74)))
$bitmap.Save((Join-Path $icons 'icon.png'),[Drawing.Imaging.ImageFormat]::Png)
$icon=[Drawing.Icon]::FromHandle($bitmap.GetHicon())
$output=[IO.File]::Create((Join-Path $icons 'icon.ico'));$icon.Save($output);$output.Dispose()
$icon.Dispose();$path.Dispose();$pen.Dispose();$accent.Dispose();$graphics.Dispose();$bitmap.Dispose()

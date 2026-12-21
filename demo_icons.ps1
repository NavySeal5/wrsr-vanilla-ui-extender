# Generate the nine numbered menu symbols at the native Dam icon size.
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force gui | Out-Null
$font=[Drawing.Font]::new('Arial',126,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$format=[Drawing.StringFormat]::new()
$format.Alignment=$format.LineAlignment=[Drawing.StringAlignment]::Center
try {
    foreach($n in 1..9){
        $bitmap=[Drawing.Bitmap]::new(192,192)
        $g=[Drawing.Graphics]::FromImage($bitmap)
        $color=@('#17655F','#9A450C','#9A450C','#354A92','#075E83','#774091','#9B2A38','#735305','#1B6256')[$n-1]
        $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($color))
        try {
            $g.SmoothingMode='AntiAlias'
            $g.TextRenderingHint='AntiAliasGridFit'
            $g.FillEllipse([Drawing.Brushes]::Black,3,3,186,186)
            $g.FillEllipse([Drawing.Brushes]::White,8,8,176,176)
            $g.FillEllipse($brush,16,16,160,160)
            $g.DrawString([string]$n,$font,[Drawing.Brushes]::White,[Drawing.PointF]::new(96,99),$format)
            $bitmap.Save((Join-Path $PWD "gui/buildmenu_demo_$n.png"),[Drawing.Imaging.ImageFormat]::Png)
        } finally {$brush.Dispose(); $g.Dispose(); $bitmap.Dispose()}
    }
} finally {$format.Dispose(); $font.Dispose()}

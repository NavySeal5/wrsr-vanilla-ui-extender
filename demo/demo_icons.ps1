# Generate the numbered menu symbols and both gravel states.
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force gui | Out-Null
$font=[Drawing.Font]::new('Arial',126,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$small=[Drawing.Font]::new('Arial',93,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$format=[Drawing.StringFormat]::new()
$format.Alignment=$format.LineAlignment=[Drawing.StringAlignment]::Center
try {
    foreach($n in (1..22)+@('gravel','gravel_active')){
        $bitmap=[Drawing.Bitmap]::new(192,192)
        $g=[Drawing.Graphics]::FromImage($bitmap)
        $number=if($n -is [int]){$n}else{19}
        $color=@('#17655F','#9A450C','#9A450C','#354A92','#075E83','#774091','#9B2A38','#735305','#1B6256','#215372','#215372','#783F77','#215372','#215372','#215372','#774091','#774091','#284780','#284780','#284780','#872D62','#872D62')[$number-1]
        if([string]$n -eq 'gravel'){$color='#A94709'}
        if([string]$n -eq 'gravel_active'){$color='#087746'}
        $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($color))
        try {
            $g.SmoothingMode='AntiAlias'
            $g.TextRenderingHint='AntiAliasGridFit'
            $g.FillEllipse([Drawing.Brushes]::Black,3,3,186,186)
            $g.FillEllipse([Drawing.Brushes]::White,8,8,176,176)
            $g.FillEllipse($brush,16,16,160,160)
            $face=if($number -lt 10){$font}else{$small}
            $g.DrawString([string]$number,$face,[Drawing.Brushes]::White,[Drawing.PointF]::new(96,99),$format)
            $bitmap.Save((Join-Path $PWD "gui/vue_demo_$n.png"),[Drawing.Imaging.ImageFormat]::Png)
        } finally {$brush.Dispose(); $g.Dispose(); $bitmap.Dispose()}
    }
} finally {$format.Dispose(); $font.Dispose(); $small.Dispose()}
New-Item -ItemType Directory -Force editor | Out-Null
$tab=[Drawing.Bitmap]::new(96,96)
$g=[Drawing.Graphics]::FromImage($tab)
try {
    $g.SmoothingMode='AntiAlias'
    $g.FillEllipse([Drawing.Brushes]::White,2,2,92,92)
    $g.FillEllipse([Drawing.Brushes]::MidnightBlue,6,6,84,84)
    foreach($y in 26,44,62){
        $g.FillRectangle([Drawing.Brushes]::Gold,23,$y,9,9)
        $g.FillRectangle([Drawing.Brushes]::White,39,$y,34,9)
    }
    $tab.Save((Join-Path $PWD 'editor/bottomtab_vue_demo.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {$g.Dispose(); $tab.Dispose()}
$letters=[Drawing.Font]::new('Arial',60,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$center=[Drawing.StringFormat]::new()
$center.Alignment=$center.LineAlignment=[Drawing.StringAlignment]::Center
try {
    foreach($key in 'a','b','e','v','l','o','r','m','h','s'){
        $icon=[Drawing.Bitmap]::new(96,96)
        $canvas=[Drawing.Graphics]::FromImage($icon)
        try {
            $canvas.SmoothingMode='AntiAlias'
            $canvas.TextRenderingHint='AntiAliasGridFit'
            $ink=if($key -eq 'a'){[Drawing.Brushes]::Teal}else{[Drawing.Brushes]::Indigo}
            $canvas.FillEllipse([Drawing.Brushes]::White,2,2,92,92)
            $canvas.FillEllipse($ink,6,6,84,84)
            $canvas.DrawString($key.ToUpperInvariant(),$letters,[Drawing.Brushes]::White,[Drawing.PointF]::new(48,49),$center)
            $icon.Save((Join-Path $PWD "editor/maintab_vue_demo_$key.png"),[Drawing.Imaging.ImageFormat]::Png)
        } finally {$canvas.Dispose(); $icon.Dispose()}
    }
} finally {$letters.Dispose(); $center.Dispose()}

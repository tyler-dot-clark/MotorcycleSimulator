# Author a deterministic, mip-safe branch atlas from the six pinned CC0 plant maps.
param([switch]$Fine)
$ErrorActionPreference='Stop'
$dir=New-Item -ItemType Directory -Force (Join-Path (Split-Path $PSScriptRoot) 'Saved/CountyScans')
foreach ($line in Get-Content (Join-Path $PSScriptRoot 'CountyBotany.sha256')) {
    if ($line -notmatch '^(([a-z_]+_01)(?:_leaves|_twig)?_(?:diff|alpha)_1k\.jpg) ([a-f0-9]{64})$') {throw 'Malformed map manifest'}
    $file,$plant,$hash=$Matches[1],$Matches[2],$Matches[3]
    $path=Join-Path $dir.FullName $file
    if (!(Test-Path -LiteralPath $path)) {
        Invoke-WebRequest "https://dl.polyhaven.org/file/ph-assets/Models/jpg/1k/$plant/$file" -UseBasicParsing -OutFile $path
    }
    if ((Get-FileHash -LiteralPath $path).Hash -ne $hash) {throw "Review changed texture $file"}
}
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;

public class CountyBotany {
    readonly bool fine;
    CountyBotany(bool detail) {fine=detail;}
    readonly Random rand=new Random(14007);
    readonly Bitmap sheet=new Bitmap(2048,2048);
    Graphics g;
    float R(double min,double max) {return (float)(min+(max-min)*rand.NextDouble());}
    PointF Step(PointF p,double angle,double len) {
        return new PointF(p.X+(float)(Math.Sin(angle)*len),p.Y-(float)(Math.Cos(angle)*len));
    }
    Bitmap Cut(string dir,string key,Rectangle rect) {
        Bitmap b=new Bitmap(rect.Width,rect.Height);
        using (Bitmap rgb=new Bitmap(Path.Combine(dir,key+"_diff_1k.jpg")))
        using (Bitmap alpha=new Bitmap(Path.Combine(dir,key+"_alpha_1k.jpg")))
        for(int y=0;y<b.Height;y++) for(int x=0;x<b.Width;x++){
            int i=rect.X+x, j=rect.Y+y;
            int a=alpha.GetPixel(i,j).R;
            if(a>80)b.SetPixel(x,y,Color.FromArgb(Math.Min(255,(a-80)*2),rgb.GetPixel(i,j)));
        }
        return b;
    }
    void Stamp(Bitmap leaf,PointF p,double yaw,float w,float h,float value) {
        var state=g.Save();
        g.TranslateTransform(p.X,p.Y);
        g.RotateTransform((float)(yaw*180/Math.PI));
        using(var attrs=new ImageAttributes()){
            ColorMatrix c=new ColorMatrix();
            c.Matrix00=value*R(.83,1.07); c.Matrix11=value*1.18f; c.Matrix22=value*1.1f;
            attrs.SetColorMatrix(c);
            g.DrawImage(leaf,new Rectangle(-(int)w/2,-(int)h,(int)w,(int)h),0,0,leaf.Width,leaf.Height,GraphicsUnit.Pixel,attrs);
        }
        g.Restore(state);
    }
    void Bark(PointF a,PointF b,float size) {
        int c=rand.Next(49,85);
        using(var pen=new Pen(Color.FromArgb(c,c-10,c-24),size)) g.DrawLine(pen,a,b);
    }
    void Branch(Bitmap[] leaves,int kind) {
        bool pine=kind==2;
        PointF start=new PointF(512,1000),p=start;
        for(int i=0;i<14;i++){
            float t=i/14f, angle=R(-.19,.19);
            PointF q=Step(p,angle,57);
            Bark(p,q,(17-14*t)*(fine?.69f:1f));
            for(int side=-1;side<=1;side+=2){
                double a=side*R(.6,1.36);
                double len=(.48+.52*Math.Sin(.74+2.24*t))*R(265,398);
                if(i>10)len*=.74;
                if(kind==1)len*=.85;
                if(fine && !pine)len*=R(.62,1.22);
                int count=pine?6:8;
                PointF stem=p;
                for(int j=0;j<count;j++){
                    double s=j/(double)count;
                    double dir=a*(1.25-.48*s)+R(-.22,.22);
                    PointF next=Step(stem,dir,len/count);
                    Bark(stem,next,(float)(7.0-5.0*s)*(fine?.67f:1f));
                    for(int k=-1;k<=1;k+=2){
                        double turn=dir+k*R(.53,1.36);
                        if(fine && !pine && rand.NextDouble()<.12)continue;
                        float height=R(72,134);
                        if(pine) Stamp(leaves[0],next,turn,height*.65f,height*1.36f,R(.78,1.62));
                        else{
                            PointF node=Step(next,turn,height*.58);
                            Bark(next,node,2);
                            for(int l=0;l<3;l++){
                                PointF bud=Step(next,turn,height*l*.167);
                                float size=fine ? R(31,67)*(kind==1?.82f:1f) : R(47,97)*(kind==1?.78f:1f);
                                Stamp(leaves[rand.Next(leaves.Length)],bud,turn+(l%2==0?1:-1)*R(.17,1.04),
                                    size*R(.36,.77),size,R(.79,1.8)*(float)(.8+.27*s));
                            }
                        }
                    }
                    stem=next;
                }
            }
            p=q;
        }
        for(int i=-2;i<=2;i++) Stamp(leaves[0],p,i*.32,fine?45:74,fine?89:144,1.44f);
    }
    void Generate(string dir) {
        using(g=Graphics.FromImage(sheet)){
            g.InterpolationMode=InterpolationMode.HighQualityBilinear;
            g.SmoothingMode=SmoothingMode.AntiAlias;
            var oak=new Bitmap[]{ Cut(dir,"island_tree_01_leaves",new Rectangle(6,4,150,519)),
                Cut(dir,"island_tree_01_leaves",new Rectangle(158,0,193,414)),
                Cut(dir,"island_tree_01_leaves",new Rectangle(518,3,167,414)) };
            var needles=new Bitmap[]{Cut(dir,"pine_tree_01_twig",new Rectangle(6,25,223,446))};
            var grass=Cut(dir,"grass_medium_01",new Rectangle(178,776,304,134));
            for(int i=0;i<4;i++){
                var state=g.Save();
                g.TranslateTransform(i%2*1024,i/2*1024);
                g.SetClip(new Rectangle(12,12,1000,1000));
                if(i<3)Branch(i<2?oak:needles,i);
                else for(int j=0;j<9;j++)
                    Stamp(grass,new PointF(R(87,937),R(891,1010)),R(-.21,.21),R(346,646),R(357,914),R(.85,1.76));
                g.Restore(state);
            }
            foreach(Bitmap b in oak)b.Dispose();
            needles[0].Dispose(); grass.Dispose();
        }
        sheet.Save(Path.Combine(dir,fine?"CountyTwigs.png":"CountyBoughs.png"),ImageFormat.Png);
        sheet.Dispose();
    }
    public static void Make(string dir,bool fine) {new CountyBotany(fine).Generate(dir);}
}
'@
[CountyBotany]::Make($dir.FullName,$Fine.IsPresent)

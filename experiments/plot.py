"""Render plots and contact sheets from runner outputs only."""
import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from PIL import Image
from pathlib import Path

def rows(name):
    with open(name+".csv", newline="") as f:
        return list(csv.DictReader(f))

summary, base, edges = rows("summary"), rows("baseline"), rows("canny")
names = ["portre", "building", "tree"]
labels = ["Portrait", "Building", "Tree"]
methods = ["mean3", "mean5", "median3", "median5"]
pct = [5,10,20]
colors = ["#b14c24", "#e09728", "#006b72", "#4544a8"]
plt.rcParams.update({"font.size":11, "text.color":"#17293b",
                     "axes.spines.top":False,"axes.spines.right":False,
                     "axes.edgecolor":"#bdc8d1","axes.titleweight":"bold"})

def export(fig, name):
    fig.savefig(Path("figures")/(name+".png"), dpi=160, bbox_inches="tight",
                pad_inches=0.2, facecolor="white")
    plt.close(fig)

for key, title, ylabel, hint in [
        ("psnr_db","Peak signal-to-noise ratio","PSNR (dB)","Higher is better"),
        ("mse","Mean squared error","MSE (gray levels squared)","Lower is better"),
        ("median_ms","Filter execution time","Median of five calls (ms)","Lower is faster")]:
    fig, axes = plt.subplots(1,3,figsize=(12,4.6),sharey=True)
    fig.subplots_adjust(top=.71,bottom=.16,wspace=.12)
    fig.text(.07,.94,title,weight="bold",size=18)
    fig.text(.07,.86,hint+"   /   Salt-and-pepper noise, 256 x 256 pixels",color="#486076")
    for ax, image, label in zip(axes, names, labels):
        ax.set_title(label)
        for j, method in enumerate(methods):
            data = [float(r[key]) for r in summary if r["image"]==image
                    and r["filter"]+r["kernel"]==method]
            ax.plot(pct,data,marker=["o","s","D","^"][j],lw=2,ls="--" if j%2 else "-",
                    label=method[:-1].title()+" "+method[-1]+"x"+method[-1],color=colors[j])
        if key=="psnr_db":
            ax.plot(pct,[float(r[key]) for r in base if r["image"]==image],
                    color="#76818b",ls=":",marker="x",label="Noisy input")
        else:
            ax.set_ylim(bottom=0)
        ax.set_xticks(pct,["5%","10%","20%"])
        ax.set_xlim(4,21)
        ax.grid(axis="y",alpha=.25)
        ax.set_xlabel("Noise density")
    axes[0].set_ylabel(ylabel)
    fig.legend(*axes[0].get_legend_handles_labels(),loc="upper right",
               bbox_to_anchor=(.94,1.0),ncol=2,frameon=False,fontsize=10)
    export(fig,key)

def tile(ax, path):
    with Image.open(path+".pgm") as im:
        ax.imshow(im,cmap="gray",vmin=0,vmax=255,interpolation="nearest")
    ax.set_xticks([])
    ax.set_yticks([])
    for s in ax.spines.values():
        s.set_visible(False)

for name,label in zip(names,labels):
    fig, axes = plt.subplots(3,6,figsize=(13,7.6))
    fig.subplots_adjust(wspace=.04,hspace=.23)
    fig.suptitle(label+"   /   Salt-and-pepper noise and restoration",y=.97,weight="bold",size=16)
    for row,p in enumerate(pct):
        ax = axes[row]
        ax[0].set_ylabel(str(p)+"%",weight="bold",size=13)
        tile(ax[0],"clean/"+name)
        tile(ax[1],f"noisy/{name}_{p:02}")
        items = [r for r in base+summary if r["image"]==name and int(r["pct"])==p]
        for col,m in enumerate(methods,2):
            tile(ax[col],f"filtered/{name}_{p:02}_{m}")
        for a,r in zip(ax[1:],items):
            a.set_xlabel(f"{float(r['psnr_db']):.2f} dB",size=10)
    for a,t in zip(axes[0],["Clean","Noisy","Mean 3x3","Mean 5x5","Median 3x3","Median 5x5"]):
        a.set_title(t,size=11)
    export(fig,name)

fig, axes = plt.subplots(1,4,figsize=(13,3.8))
fig.subplots_adjust(wspace=.04)
tile(axes[0],"clean/building")
axes[0].set_title("Clean building")
for ax,r in zip(axes[1:],edges):
    lo,hi = r["low"],r["high"]
    tile(ax,f"canny/building_{lo}_{hi}")
    ax.set_title(f"Low {lo}   /   High {hi}")
    ax.set_xlabel(f"{int(r['edge_pixels']):,} pixels   ({float(r['percent']):.2f}%)")
fig.suptitle("Canny   /   5x5 Gaussian, sigma 1.2",weight="bold",size=16,y=1.04)
export(fig,"canny")

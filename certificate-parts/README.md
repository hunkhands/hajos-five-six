# Assembling the two larger certificates from a Git clone

The source tree stores two large certificates in numbered pieces. From the root of a fresh clone, join them in filename order. Both downloadable research archives already contain the assembled files. [Download a complete archive](https://github.com/hunkhands/hajos-five-six/releases/tag/v1)

```sh
cat certificate-parts/catlin-5.lrat.gz.part-* > catlin-5.lrat.gz
cat certificate-parts/13-5.gz.part-* > critical-witnesses/13-5.gz
shasum -a 256 -c SHA256SUMS
```

On Linux, `sha256sum -c SHA256SUMS` also verifies the reconstructed files and the other published inputs. The five-color Catlin certificate and the order-13 catalogue certificate use different readers. [Catlin checker](../verify_catlin.py) · [Catalogue replay](../replay_catalogue.py)

# Manuscrit H3

Le manuscrit est composé en français dans une maquette scientifique à deux colonnes.
Il sépare les démonstrations exactes, les figures synthétiques et les mesures empiriques
qui restent à produire. L'auteur est Sergio Randriamihoatra.

## Figures

- figures/pipeline.tex : pipeline d'expérience, inclus comme schéma vectoriel.
- figures/comparaison_orientation_affine.pdf : comparaison analytique des réponses sur
  des images affines, calculée à partir de la proposition.
- figures/bruit_blanc_analytique.pdf : espérances théoriques sous bruit blanc indépendant,
  sans lissage.
- figures/profils_marche_ligne.pdf : réponses des fonctions partagées sur une marche et
  une ligne synthétiques, après les flous H3.
- Les graphes de résultats BSDS restent absents tant qu'aucun run ne confirme l'adaptateur
  et l'évaluateur de référence.

## Régénération des figures

Depuis ce dossier, exécuter :

    python3 scripts/plot_operator_probe.py

Le script compile une sonde C++ qui appelle l'adaptateur H3 et les opérateurs partagés,
puis écrit les figures en PDF, SVG et PNG. Il vérifie aussi par énumération exacte des
512 patches binaires le maximum utilisé dans la preuve de la borne.

Le manuscrit ouvert se compile avec l'éditeur LaTeX intégré. En ligne de commande, ses
dépendances sont un compilateur C++17, Python 3, NumPy, Matplotlib, pdfLaTeX, TikZ et
BibTeX. Les images BSDS500 ne sont pas redistribuées avec le projet.

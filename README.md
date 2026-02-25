# GPU Driven Frustum Culling + TAA (GKit)

## Description

Ce projet est une implémentation d’un pipeline de rendu **GPU-driven** intégrant :

- Frustum Culling entièrement sur GPU (Compute Shader)
- MultiDrawIndirectCount (rendu indirect piloté par GPU)
- Deferred Shading
- Temporal Anti-Aliasing (TAA) adaptatif

Le projet est développé à partir de **GKit**

---

## Objectifs

- Implémenter un pipeline entièrement GPU-driven  
- Mettre en place un TAA stable et adaptatif  

---

## Architecture

### 1️⃣ Frustum Culling GPU

- Découpage de la scène en blocs 3D (AABB)
- Un compute shader teste chaque bloc contre le frustum
- Les blocs visibles génèrent une commande de draw indirect
- Le nombre de draw calls est écrit dans un buffer compteur
- Utilisation de la fonction : glMultiDrawArraysIndirectCountARB()

Le CPU ne connaît pas le nombre exact de draws à effectuer.

---

### 2️⃣ Deferred Rendering

Pipeline en plusieurs passes :

- Geometry Pass → GBuffer (albedo, normal, depth)
- Lighting Pass → Calcul des lumières
- Accumulation Pass → TAA
- Display Pass → Affichage final

---

### 3️⃣ Temporal Anti-Aliasing (TAA)

- Jitter appliqué à la matrice de projection
- Reprojection via depth buffer
- Accumulation adaptative basée sur :
  - vitesse caméra
  - vitesse pixel
- Limite d’accumulation à 16 frames pour éviter le ghosting

---

## Performances (référence)

Scène complète visible :

- CPU : ~1 ms  
- GPU : ~12 ms  

Le CPU est presque totalement libéré grâce à l’approche GPU-driven.

---

## Technologies utilisées

- OpenGL 4.5+
- Compute Shaders
- SSBO
- MultiDrawIndirectCount (ARB_indirect_parameters)
- Deferred Shading
- Temporal Anti-Aliasing
- GKit

---

## Auteur

Noah COLLIAT  
Master ID3D UCBL1  

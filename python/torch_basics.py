import torch
from torchvision import datasets, transforms

# t1 = torch.Tensor
# t1 = torch.randn(8, 8, 3, 12, dtype=torch.float32, device="mps", requires_grad=False)
# t2 = torch.randn(8, 8, 3, 12, dtype=torch.float32, device="mps", requires_grad=False)



# Last two axes are matrices: [3, 12] @ [12, 3] -> [3, 3], batch axes [8, 8] stay
# tret = t1 @ t2.transpose(-2, -1)

# print(t1)
# print(t2)
# print(tret)

# ds = datasets.CIFAR10(root="data", train=True, 
#                       download=True, transform=transforms.ToTensor())
# dataloader = torch.utils.data.DataLoader(ds, batch_size=8, shuffle=True)

# images, labels = next(iter(dataloader))
# print(images.shape, labels)     # [8, 3, 32, 32], 8 class indices

# MatMul
t1 = torch.randn((15000,15000), device ="mps")
t2 = torch.randn((15000,15000), device = "mps")

tret = t1@t2

print(t1)
print(t2)
print(tret)
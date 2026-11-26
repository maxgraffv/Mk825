import torch

# t1 = torch.Tensor
t1 = torch.randn(8, 8, 3, 12, dtype=torch.float32, device="mps", requires_grad=False)
t2 = torch.randn(8, 8, 3, 12, dtype=torch.float32, device="mps", requires_grad=False)



# Last two axes are matrices: [3, 12] @ [12, 3] -> [3, 3], batch axes [8, 8] stay
tret = t1 @ t2.transpose(-2, -1)

print(t1)
print(t2)
print(tret)